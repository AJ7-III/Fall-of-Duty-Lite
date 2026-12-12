// Copies new campaign takes into .voice-sources, records them in ingest.json, and rebuilds the voice bank.
//
//   node tools/ingest-campaign-voices.mjs <folder> [--dry-run]
//
// A file named after a line ID (for example ArrayFleetRelay.mp3) is ingested for that line and replaces any
// earlier take. An unrenamed ElevenLabs download is matched by voice: each voice's files are taken oldest
// first and assigned to that speaker's lines that still have no take, in catalog order. Generate each
// speaker's lines in the order printed by --dry-run, or rename the files if you skip or redo one.
import { createHash } from "node:crypto";
import { spawnSync } from "node:child_process";
import { copyFileSync, existsSync, mkdirSync, readdirSync, readFileSync, renameSync, writeFileSync } from "node:fs";
import { basename, extname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const root = fileURLToPath(new URL("..", import.meta.url));
const args = process.argv.slice(2);
const dryRun = args.includes("--dry-run");
const folder = args.find((arg) => !arg.startsWith("--"));
const voiceDir = join(root, ".voice-sources");
const rawDir = join(voiceDir, "raw");
const mappingPath = join(voiceDir, "ingest.json");

const catalog = readFileSync(join(root, "campaign_dialogue.inc"), "utf8");
const voiced = catalog.split("\n")
  .map((line) => line.match(/^CAMPAIGN_LINE\((\w+), ("[^"]*"), ("[^"]*"), (Radio|Direct)\)$/))
  .filter(Boolean)
  .map((match) => ({ id: match[1], speaker: JSON.parse(match[2]), text: JSON.parse(match[3]) }));
const byId = new Map(voiced.map((line) => [line.id, line]));
const sources = existsSync(mappingPath) ? JSON.parse(readFileSync(mappingPath, "utf8")) : {};
const sha256 = (data) => createHash("sha256").update(data).digest("hex");

// ElevenLabs names downloads ElevenLabs_<date>T<hh>_<mm>_<ss>_<Voice - description>_<settings>.mp3.
const elevenLabsVoice = (name) => name.match(/^ElevenLabs_[^_]+_\d\d_\d\d_(.+?)(?: - [^_]*)?_/)?.[1]?.trim();
const voiceSpeaker = new Map();
for (const [id, source] of Object.entries(sources)) {
  const voice = elevenLabsVoice(source.filename);
  if (voice && byId.has(id)) voiceSpeaker.set(voice, byId.get(id).speaker);
}
const missing = () => voiced.filter((line) => !sources[line.id]);

if (!folder) {
  const waiting = missing();
  console.log(waiting.length ? `${waiting.length} lines still need a take:` : "Every voiced line has a take.");
  for (const line of waiting) console.log(`  ${line.id.padEnd(22)} ${line.speaker.padEnd(11)} ${line.text}`);
  console.log("\nUsage: node tools/ingest-campaign-voices.mjs <folder with new takes> [--dry-run]");
  process.exit(0);
}

const audio = /\.(mp3|wav|m4a|flac|ogg)$/i;
const knownHashes = new Map(Object.entries(sources).map(([id, source]) => [source.sha256, id]));
const files = readdirSync(resolve(folder)).filter((name) => audio.test(name)).sort();
const plan = [];
const unmatched = [];
const queues = new Map();
for (const name of files) {
  const path = join(resolve(folder), name);
  const hash = sha256(readFileSync(path));
  if (knownHashes.has(hash)) continue; // Already ingested.
  const id = basename(name, extname(name));
  if (byId.has(id)) {
    plan.push({ id, path, name, hash });
    continue;
  }
  const voice = elevenLabsVoice(name);
  const speaker = voice && voiceSpeaker.get(voice);
  if (!speaker) {
    unmatched.push(name);
    continue;
  }
  if (!queues.has(speaker)) queues.set(speaker, []);
  queues.get(speaker).push({ path, name, hash });
}
const named = new Set(plan.map((entry) => entry.id));
for (const [speaker, queue] of queues) {
  const open = missing().filter((line) => line.speaker === speaker && !named.has(line.id));
  if (queue.length > open.length) {
    console.error(`${queue.length} new ${speaker} takes but only ${open.length} ${speaker} lines need one. ` +
                  "Rename the extra files to their line IDs.");
    process.exit(1);
  }
  queue.forEach((file, i) => plan.push({ id: open[i].id, ...file }));
}
if (new Set(plan.map((entry) => entry.id)).size !== plan.length) {
  console.error("Two files map to the same line. Keep one take per line ID.");
  process.exit(1);
}

for (const { id, name } of plan) console.log(`${id.padEnd(22)} <- ${name}\n${"".padEnd(26)}"${byId.get(id).text}"`);
for (const name of unmatched) console.log(`Skipped ${name}: rename it to a line ID, for example ArrayFleetRelay.mp3.`);
if (!plan.length) console.log("No new takes found.");
if (dryRun || !plan.length) process.exit(unmatched.length && !plan.length ? 1 : 0);

mkdirSync(rawDir, { recursive: true });
for (const { id, path, name, hash } of plan) {
  const target = join(rawDir, name);
  if (existsSync(target) && sha256(readFileSync(target)) !== hash) {
    console.error(`${target} already exists with different audio. Rename the new file.`);
    process.exit(1);
  }
  copyFileSync(path, target);
  sources[id] = { filename: name, sha256: hash };
}
const ordered = Object.fromEntries(voiced.filter((line) => sources[line.id]).map((line) => [line.id, sources[line.id]]));
writeFileSync(mappingPath + ".tmp", JSON.stringify(ordered, null, 2) + "\n");
renameSync(mappingPath + ".tmp", mappingPath);

const build = spawnSync(process.execPath, [join(root, "tools", "build-campaign-voices.mjs")], { stdio: "inherit" });
if (build.status !== 0) process.exit(build.status ?? 1);
console.log("Rebuild the game so it picks up the new voice timing, for example: cmake --build build/host");
