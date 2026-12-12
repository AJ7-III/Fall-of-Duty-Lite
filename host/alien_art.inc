// Shared by the animation poses. Keep ring counts and part order independent
// of pose so that every frame can reuse the bind mesh's triangles.
#ifndef ESP_PLATFORM
void writeLanternEye(CreatureWriter& w, Vec3 center, float sign, float scale,
                     uint16_t socket, uint16_t glow, uint16_t pupil, uint16_t glint) {
    const Vec3 axis = normalized({sign * .42f, .18f, 1});
    const Vec3 longEdge{sign * .87f, .44f, -.4f};
    const auto at = [&](float depth) { return center + axis * (depth * scale); };
    // Recessed rim, convex iris, a dark vertical pupil and a single catchlight.
    w.tube({at(-.048f), at(.004f), at(.023f)}, {.066f*scale,.091f*scale,.063f*scale},
           {.042f*scale,.058f*scale,.039f*scale}, 8, longEdge, socket);
    w.tube({at(.012f), at(.03f), at(.042f)}, {.073f*scale,.063f*scale,0},
           {.043f*scale,.034f*scale,0}, 8, longEdge, glow, false);
    const Vec3 c = at(.043f);
    const Vec3 up{0,.032f*scale,-.005f*scale}, side{.012f*scale,0,-sign*.005f*scale};
    w.quad(c - side, c - up, c + side, c + up, center, pupil);
    const Vec3 spark = c + (up + side) * .51f + axis * .003f;
    w.quad(spark - side * .58f, spark - up * .23f, spark + side * .58f, spark + up * .23f, center, glint);
}

void writeCarapace(CreatureWriter& w, const CreaturePose& pose, float hipY, float puff,
                   bool armored, uint16_t skin, uint16_t dark, uint16_t ivory, uint16_t light, uint16_t shell) {
    const Vec3 up{0,1,0}, across{1,0,0};
    const auto at = [&](float x, float y, float z) { return Vec3{x * puff, y + hipY, z * puff}; };
    // The split forehead curls back towards the trailing feelers.
    for (float s : {-1.f, 1.f}) {
        const Vec3 brow = at(s*.055f,.747f,.365f);
        const Vec3 arch = at(s*.223f,.87f,.167f);
        const Vec3 tip = at(s*(armored ? .57f : .39f), armored ? 1.18f : .955f, -.22f);
        w.tube({brow, arch, at(s*.31f,.927f,-.033f), tip},
               {.028f,.123f,.109f,0}, {.032f,.113f,.087f,0}, 8, up, armored ? ivory : skin);
        w.tube({brow, arch + Vec3{0,.107f,.045f}, tip}, {.009f,.024f,0},
               {.012f,.016f,0}, 5, across, light);
        // Lamellae flare apart when the chest mouth opens.
        for (int k = 0; k < 3; ++k) {
            const float slide = .085f * k;
            const float flare = .05f * pose.jaw + .019f * k;
            const Vec3 root = at(s*(.35f + slide*.5f),.66f-slide,.204f);
            const Vec3 rib = at(s*(.515f+flare),.696f-slide,.115f);
            const Vec3 end = at(s*(.67f+flare), .735f-slide, -.115f);
            w.tube({root, rib, end}, {.03f,.067f,0}, {.034f,.077f,0},
                   6, up, armored ? ivory : k == 1 ? dark : skin);
            w.tube({root + Vec3{0,-.024f,.017f},rib + Vec3{0,-.036f,.062f},end},
                   {.009f,.012f,0}, {.009f,.014f,0}, 4, up, light);
        }
        // Overlapping shoulder shells give the Enforcer a broader, stepped outline.
        if (armored) {
            for (int i = 0; i < 2; ++i) {
                const float step = .113f * i;
                const Vec3 root = at(s*(.35f + step),.86f-step,.036f);
                const Vec3 crest = at(s*(.55f + step),.893f-step,.004f);
                const Vec3 end = at(s*(.786f + step),.82f-step,-.13f);
                w.tube({root, crest, end}, {.135f,.134f,0}, {.215f,.201f,0}, 8, up, i ? shell : dark);
                w.tube({root + Vec3{0,.015f,.216f},crest + Vec3{0,.01f,.205f},end},
                       {.029f,.041f,0}, {.024f,.031f,0}, 6, up, ivory);
            }
        }
    }
    // A tail of paired luminous spots makes the walking silhouette readable from behind.
    for (int i = 0; i < 4; ++i) {
        const float y = .2f + .158f*i;
        const Vec3 base = at(0,y,-.188f);
        w.tube({base, at(0,y+.036f,-.27f), at(0,y+.095f,-.315f)},
               {.126f,.104f,0}, {.084f,.082f,0}, 6, across, i % 2 ? dark : skin);
        for (float s : {-1.f, 1.f})
            w.spike(at(s*.044f,y+.057f,-.256f), at(s*.058f,y+.091f,-.317f), across, .022f, light);
    }
}
#endif

void buildHatchling(Mesh& mesh, uint16_t firstMat, bool detailed) {
    const auto mat = [&](Surface s) { return uint16_t(firstMat + s); };
    CreatureWriter w(mesh.vertices, &mesh.triangles);
    const Vec3 side{1,0,0}, up{0,1,0};
    const int sides = detailed ? 12 : 7;
    // Pip has the adults' split crest, luminous eyes and curved fin tips.
    w.tube({{0,-.29f,-.012f},{0,-.18f,0},{0,.017f,0},{0,.16f,-.025f},{0,.217f,-.035f}},
           {.048f,.207f,.296f,.204f,0}, {.058f,.155f,.228f,.154f,0}, sides, side, mat(AlienSkin));
    w.tube({{0,-.164f,.054f},{0,-.16f,.135f},{0,-.144f,.188f}},
           {.131f,.143f,0},{.1f,.1f,0}, sides, side, mat(AlienTooth));
    for (float s : {-1.f, 1.f}) {
        const Vec3 center{s*.119f,.026f,.187f};
        const Vec3 dir{s*.3f,0,1};
        w.tube({center-dir*.061f,center,center+dir*.039f,center+dir*.057f},
               {.084f,.089f,.071f,0},{.098f,.104f,.078f,0}, sides, side, mat(AlienMaw));
        w.tube({center+dir*.038f,center+dir*.061f,center+dir*.069f},
               {.056f,.048f,0},{.069f,.057f,0}, sides, side, mat(AlienGlow));
        const Vec3 pupil = center + dir*.068f;
        w.tube({pupil,pupil+dir*.01f}, {.032f,0},{.046f,0}, 7,side,mat(AlienMaw),false);
        w.spike(pupil + Vec3{-.013f,.023f,.009f},pupil + Vec3{-.013f,.027f,.024f},side,.013f,mat(RayCore));
        w.tube({{s*.2f,.04f,-.03f},{s*.309f,.147f,-.109f},{s*.405f,.195f,-.194f}},
               {.058f,.078f,0},{.058f,.05f,0}, 6,up,mat(ScoutPurple));
        w.tube({{s*.183f,-.124f,0},{s*.272f,-.206f,-.032f},{s*.351f,-.18f,-.129f}},
               {.058f,.047f,0},{.048f,.055f,0}, 5,up,mat(AlienSinew));
        const Vec3 tip{s*.102f,.335f,-.037f};
        w.tube({{s*.046f,.165f,0},{s*.071f,.269f,-.033f},tip},
               {.026f,.014f,0},{.022f,.014f,0}, 5,side,mat(AlienSinew));
        w.tube({tip-up*.041f,tip,tip+up*.045f},{.016f,.043f,0},{.016f,.042f,0},6,side,mat(CargoAmber));
    }
    w.tube({{-.048f,-.06f,.211f},{0,-.076f,.222f},{.048f,-.06f,.211f}},
           {.008f,.014f,0},{.008f,.011f,0},5,up,mat(AlienMaw));
    for (auto& v : mesh.vertices) v.u = v.v = 0;
    finalizeProceduralMesh(mesh);
}
