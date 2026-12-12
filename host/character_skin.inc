// Desktop characters share a continuous surface at the shoulders and hips.
// Keep the torso edges in the torso's pose group. The first limb section can
// then turn, plant or brace independently without pulling those edges apart.
namespace skin {
using Body = std::array<uint32_t, 16>;
using Opening = std::array<uint32_t, 12>;
using Pair = std::array<Opening, 2>;

Body contour(CreatureWriter& w, Vec3 center, float width, float depth, bool cut = false) {
    Body ring{};
    for (int k = 0; k < 16; ++k) {
        if (cut && k % 8 > 2 && k % 8 < 6) continue;
        const float t = k * (pi / 8);
        ring[k] = w.push(center + Vec3{width * std::sin(t), 0, depth * std::cos(t)});
    }
    return ring;
}

void join(CreatureWriter& w, const Body& lower, const Body& upper, uint16_t mat, bool cut = false) {
    for (int k = 0; k < 16; ++k) {
        if (cut && k % 8 >= 2 && k % 8 < 6) continue;
        const int n = (k + 1) % 16;
        w.panel(lower[k], lower[n], upper[n], upper[k], mat);
    }
}

// Each side of the seat shares the center gusset with its opposite leg.
Pair hips(CreatureWriter& w, const Body& waist, Vec3 center, float width, float depth, uint16_t mat) {
    const auto belt = contour(w, center, width, depth);
    join(w, belt, waist, mat);
    Pair legs{};
    for (int i = 0; i < 2; ++i)
        for (int k = 0; k <= 8; ++k) legs[i][k] = belt[i ? k : (16 - k) % 16];
    for (int k = 9; k < 12; ++k) {
        const float t = (k - 8) * (pi / 4);
        legs[0][k] = legs[1][k] = w.push(center + Vec3{0, -.83f * depth * std::sin(t), -depth * std::cos(t)});
    }
    return legs;
}

// An open band on each side of the rib cage gives the sleeve its own
// armhole. Its top edge follows the shoulder line down from the collar.
Pair shoulders(CreatureWriter& w, const Body& chest, Vec3 center, float width, float depth,
               float rise, const Body& collar, uint16_t mat) {
    const auto middle = contour(w, center, width, depth, true);
    const auto top = contour(w, center + Vec3{0, rise, 0}, width * .94f, depth * .83f);
    join(w, chest, middle, mat, true);
    join(w, middle, top, mat, true);
    join(w, top, collar, mat);
    Pair arms{};
    for (int i = 0; i < 2; ++i) {
        const auto at = [i](int k) { return i ? k : 16 - k; };
        auto& rim = arms[i];
        rim[0] = middle[at(2)];
        rim[6] = middle[at(6)];
        for (int k = 0; k < 5; ++k) {
            rim[k + 1] = top[at(2 + k)];
            rim[k + 7] = chest[at(6 - k)];
        }
    }
    return arms;
}

struct Limb {
    CreatureWriter& w;
    Opening rim;
    float side;
    Vec3 axis;
    Vec3 front{0, 0, 1};

    // Spread pronation over the forearm instead of twisting a narrow wrist.
    void turnToward(Vec3 thumb, float amount) {
        const float angle = std::atan2(dot(cross(front, thumb), axis), dot(front, thumb)) * amount;
        front = front * std::cos(angle) + cross(axis, front) * std::sin(angle);
    }

    template<size_t N>
    void connect(const std::array<uint32_t,N>& a, const std::array<uint32_t,N>& b,
                 uint16_t mat, bool thumbOpening = false) {
        for (size_t k = 0; k < N; ++k) {
            const size_t j = (k + 1) % N;
            if (thumbOpening && (k == 0 || j == 0)) continue;
            if (side > 0) w.panel(a[j], a[k], b[k], b[j], mat);
            else w.panel(a[k], a[j], b[j], b[k], mat);
        }
    }

    // Parallel transport keeps the circular sections from flipping over when
    // a bent joint passes through the reference direction of the old loft.
    void extend(Vec3 center, Vec3 tangent, float depth, float width, uint16_t mat, bool thumbOpening = false) {
        const Vec3 next = normalized(tangent);
        const float bend = std::max(.0001f, 1.f + dot(axis, next));
        front = normalized(front - (axis + next) * (dot(front, next) / bend));
        axis = next;
        const Vec3 across = cross(front, axis) * side;
        Opening ring;
        for (int k = 0; k < 12; ++k) {
            const float t = k * (pi / 6);
            ring[k] = w.push(center + front * (depth * std::cos(t)) + across * (width * std::sin(t)));
        }
        connect(rim, ring, mat, thumbOpening);
        rim = ring;
    }
};

void leg(CreatureWriter& w, const Opening& rim, float s, Vec3 hip, Vec3 knee, Vec3 ankle, float scale, uint16_t mat) {
    // Align the outside of each thigh with the widest part of its hip.
    Limb limb{w, rim, s, {0, -1, 0}, {-s * .5f, 0, .8660254f}};
    const Vec3 thigh = knee - hip, shin = ankle - knee;
    limb.extend(hip + thigh * .29f, thigh, .103f * scale, .098f * scale, mat);
    limb.extend(hip + thigh * .64f, thigh, .089f * scale, .086f * scale, mat);
    limb.extend(hip + thigh * .87f, thigh, .074f * scale, .073f * scale, mat);
    limb.extend(knee, normalized(thigh) + normalized(shin), .074f * scale, .071f * scale, mat);
    limb.extend(knee + shin * .23f, shin, .069f * scale, .067f * scale, mat);
    limb.extend(knee + shin * .50f, shin, .065f * scale, .063f * scale, mat);
    limb.extend(ankle, shin, .048f * scale, .049f * scale, mat);
    w.cap(limb.rim, ankle + Vec3{0,-.029f * scale,0}, mat, s > 0);
}

// Split the same palm loop into four fingers. The webs between fingers
// and the opening at the base of the thumb reuse the surrounding indices.
void hand(Limb& arm, Vec3 wrist, float curl, uint16_t material, uint16_t claw = 0) {
    auto& w = arm.w;
    const float s = arm.side;
    const Vec3 dir = arm.axis;
    const Vec3 thumb = arm.front;
    const Vec3 palm = cross(dir, thumb) * s;
    const float pitch = claw ? .045f : .019f, reach = claw ? .122f : .082f;
    const float thickness = pitch * .88f;
    arm.extend(wrist + dir * (.28f * reach), dir, 1.69f*pitch, 1.16f*pitch, material);
    const auto heel = arm.rim;
    arm.extend(wrist + dir * (.72f * reach), dir, 2.08f*pitch, 1.09f*pitch, material, true);

    using Digit = std::array<uint32_t,6>;
    const auto segment = [&](Digit& base, Vec3 at, Vec3 x, Vec3 y, uint16_t mat) {
        Digit ring;
        for (int i=0; i<6; ++i) {
            const float t = i * (pi/3);
            ring[i] = w.push(at + x * std::cos(t) + y * std::sin(t));
        }
        arm.connect(base, ring, mat);
        base = ring;
    };
    Digit opposing{heel[11],heel[0],heel[1],arm.rim[1],arm.rim[0],arm.rim[11]};
    const Vec3 root = wrist + dir * (.54f * reach);
    const auto pad = [&](Vec3 at, Vec3 along, float radius, uint16_t mat) {
        const Vec3 z = normalized(along), a = normalized(cross(palm,z)) * s, b = cross(z,a) * s;
        segment(opposing, at, (a*.5f+b*.8660254f)*radius, (a*.8660254f-b*.5f)*radius, mat);
    };
    const Vec3 padAt = root + thumb*(2.34f*pitch) + palm*(.63f*pitch) + dir*(.16f*reach);
    const Vec3 joint = padAt + dir*(.30f*reach) + palm*(.69f*pitch) - thumb*(.33f*pitch*curl);
    const Vec3 tip = joint + dir*(.23f*reach) + palm*(.28f*pitch) - thumb*(.89f*pitch*curl);
    pad(padAt,joint-root,.73f*pitch,material);
    pad(joint,tip-padAt,.58f*pitch,material);
    pad(tip,tip-joint,.45f*pitch,material);
    w.cap(opposing, tip + normalized(tip-joint)*(claw ? .052f : .008f), claw ? claw : material, s > 0);

    Opening edge;
    std::array<uint32_t,5> web;
    for (int j=0; j<=4; ++j) {
        const float x = 2.f - j;
        const Vec3 at = wrist + dir*(reach * (1.f - .033f*x*x)) + thumb*(pitch*x);
        edge[1+j] = w.push(at - palm*thickness);
        edge[11-j] = w.push(at + palm*thickness);
        web[j] = w.push(at - dir*(.077f*reach));
    }
    edge[0] = web.front();
    edge[6] = web.back();
    arm.connect(arm.rim,edge,material);
    constexpr float lengthScale[]{.93f,1.f,.94f,.76f};
    for (int i=0; i<4; ++i) {
        Digit digit{web[i],edge[1+i],edge[2+i],web[i+1],edge[10-i],edge[11-i]};
        const float x = 1.5f - i, len = lengthScale[i] * (claw ? .212f : .084f);
        const float radius = pitch * (i == 3 ? .43f : .48f);
        const float bend = curl * (.84f + .11f*i);
        const float spread = x * (claw ? .103f : .052f) * (1.15f - .68f*curl);
        Vec3 at = wrist + dir*(reach*(1.f - .033f*x*x)) + thumb*(pitch*x);
        const auto jointAt = [&](float distance, float angle, float scale, uint16_t mat) {
            const Vec3 axis = dir*std::cos(angle) + palm*std::sin(angle);
            at += (axis + thumb*spread) * (len*distance);
            segment(digit,at,thumb*(radius*scale),cross(thumb,axis)*(s*radius*scale),mat);
        };
        jointAt(.39f,.34f*bend,1.f,material);
        jointAt(.29f,1.38f*bend,.90f,material);
        jointAt(claw ? .15f : .22f,2.05f*bend,claw ? .64f : .76f,claw ? claw : material);
        const Vec3 end = dir*std::cos(2.51f*bend) + palm*std::sin(2.51f*bend);
        w.cap(digit, at + end*(len*(claw ? .31f : .10f)), claw ? claw : material, s > 0);
    }
}
} // namespace skin
