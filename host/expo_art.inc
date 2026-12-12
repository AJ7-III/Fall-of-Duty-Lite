// Included after Builder and MeshWriter. World geometry stays immutable during play.
// Only moving parts are instanced, so opening the gate never rebuilds a light map.
void expoProps(Assets& a, Builder& b) {
    const auto m = [&](Surface s) { return b.surfaceMat(s); };
    const auto box = [&](Mesh& mesh, Vec3 center, Vec3 radius, Surface s) {
        MeshWriter{mesh}.box(center-radius, center+radius, m(s));
    };
    auto& truck = a.generatorTruck;
    box(truck, {0,.66f,0}, {1,.26f,2.23f}, CabinGreen);
    box(truck, {0,1.05f,1.46f}, {.98f,.18f,.74f}, CabinGreen);
    box(truck, {0,1.28f,.18f}, {.89f,.47f,.73f}, CarGlass);
    box(truck, {0,1.81f,.18f}, {1,.07f,.82f}, CabinCream);
    box(truck, {0,1.92f,.18f}, {.52f,.07f,.12f}, CargoAmber);
    box(truck, {0,1.17f,-1.45f}, {.72f,.42f,.62f}, Brass);
    box(truck, {0,1.61f,-1.45f}, {.77f,.06f,.66f}, CargoInset);
    for (int k=-3; k<=3; ++k) box(truck, {k*.155f,1.24f,-2.09f}, {.042f,.21f,.02f}, Iron);
    for (float side : {-1.f, 1.f}) {
        box(truck, {side*.92f,1.06f,-1.36f}, {.08f,.22f,.86f}, CabinGreen);
        box(truck, {side*.98f,.86f,0}, {.045f,.065f,2.18f}, RoadLine);
        box(truck, {side*.73f,1,2.21f}, {.2f,.12f,.05f}, CabinLit);
        box(truck, {side*.78f,.87f,-2.23f}, {.12f,.16f,.04f}, RedRunner);
        for (float z : {-.53f,.9f}) box(truck, {side*.9f,1.33f,z}, {.055f,.45f,.055f}, CabinGreen);
        box(truck, {0,.55f,side*2.23f}, {1.04f,.09f,.1f}, Steel);
    }
    MeshWriter wheel{a.truckWheel};
    for (int i = 0; i < 12; ++i) {
        const auto rim = [](int n) { return Vec3{0,.46f*std::cos(n*pi/6),.46f*std::sin(n*pi/6)}; };
        const Vec3 u = rim(i), v = rim(i+1), dx{.17f,0,0};
        wheel.quad(u-dx,v-dx,v+dx,u+dx,m(Tire));
        for (float side : {-1.f,1.f}) {
            const Vec3 x = dx*side;
            const Vec3 p = side < 0 ? v : u, q = side < 0 ? u : v;
            wheel.quad(x+p,x+q,x+q*.52f,x+p*.52f,m(Tire));
            wheel.tri(x,x+p*.52f,x+q*.52f,m(i%3 ? Steel : Iron));
        }
    }
    // Parabolic reflector with a rolled lip, shadowed backing and central feed.
    MeshWriter dish{a.expoDish};
    const int sides = b.desktopDetail() ? 32 : 16;
    const auto ring = [sides](int i, float r) {
        const float t = 2*pi*i/sides;
        return Vec3{r*std::cos(t),r*std::sin(t),.105f*r*r};
    };
    for (int i = 0; i < sides; ++i) {
        for (int j = 0; j < 3; ++j) {
            const float r = j*1.55f, outer = r+1.55f;
            const auto p = ring(i,r), q = ring(i+1,r), u = ring(i,outer), v = ring(i+1,outer);
            if (j) dish.quad(p,u,v,q,m(i%4 ? ScoutPearl : Steel));
            else dish.tri(p,u,v,m(Steel));
            dish.quad(q,v,u,p,m(i%3 ? CabinSlate : Steel));
        }
        const auto p = ring(i,4.65f), q = ring(i+1,4.65f);
        dish.quad(p,q,q+Vec3{0,0,.17f},p+Vec3{0,0,.17f},m(CargoTeal));
        if (i%(sides/4) == 0) dish.quad(p,ring(i,.08f)+Vec3{0,0,3.8f},
            ring(i,.08f)+Vec3{.1f,.06f,3.8f},p+Vec3{.1f,.06f,0},m(Iron));
    }
    box(a.expoDish, {0,0,3.8f}, {.25f,.25f,.3f}, CargoAmber);
    box(a.expoDish, {0,0,1.85f}, {.09f,.09f,1.85f}, Iron);
    MeshWriter crystals{a.crystalWall};
    for (int i = 0; i < 9; ++i) {
        const float x = (i-4)*.55f, y = 3.2f + (i*7%5)*.16f;
        const Vec3 l{x-.32f,0,0}, r{x+.32f,0,0}, tip{x-.12f,y,0};
        for (float side : {-1.f,1.f}) {
            const auto mid = Vec3{x,1.3f,.32f*side};
            const auto p = side < 0 ? r : l, q = side < 0 ? l : r;
            crystals.tri(p,q,mid,m(AlienHull));
            crystals.tri(p,mid,tip,m(i%2 ? ScoutPurple : AlienTrim));
            crystals.tri(mid,q,tip,m(AlienGlow));
        }
    }
    box(a.supplyCase, {0,.28f,0}, {.55f,.26f,.34f}, CabinGreen);
    box(a.supplyCase, {0,.55f,0}, {.59f,.055f,.37f}, Iron);
    for (float side : {-1.f,1.f}) {
        box(a.supplyCase, {side*.41f,.31f,0}, {.055f,.3f,.36f}, Brass);
        box(a.supplyCase, {0,.29f,.35f*side}, {.17f,.05f,.015f}, CargoTeal);
        box(a.supplyCase, {0,.29f,.35f*side}, {.05f,.17f,.016f}, CargoTeal);
    }
    box(a.scoreSegment, {}, {.55f,.105f,.05f}, CargoAmber);
    // Stitched panels on a striped inflatable. Close both poles with fans.
    const int panels = b.desktopDetail() ? 16 : 10;
    const auto globe = [panels](int band, int panel) {
        const float angle = (panel % panels) * (2 * pi / panels);
        const float latitude = (band - 4) * pi / 8;
        const float r = mission_detail::expo::ballRadius * std::cos(latitude);
        return Vec3{r * std::sin(angle), mission_detail::expo::ballRadius * std::sin(latitude), r * std::cos(angle)};
    };
    MeshWriter globeMesh{a.planetBall};
    constexpr Surface stripes[]{ScoutPurple, CargoTeal, Ivory, Terracotta, CargoAmber, Brass, Ivory, ScoutPurple};
    const Vec3 pole{0, mission_detail::expo::ballRadius, 0};
    for (int i = 0; i < panels; ++i) {
        globeMesh.tri(pole * -1, globe(1,i+1), globe(1,i), m(stripes[0]));
        for (int j = 1; j < 7; ++j) {
            const auto patch = j == 3 && i % 5 == 1 ? RedRunner : stripes[j];
            globeMesh.quad(globe(j,i), globe(j,i+1), globe(j+1,i+1), globe(j+1,i), m(patch));
        }
        globeMesh.tri(globe(7,i), globe(7,i+1), pole, m(stripes[7]));
    }
    for (int x=-2; x<=2; ++x) for (int y=0; y<2; ++y)
        box(a.fieldLamp, {x*.48f,y*.47f,0}, {.2f,.18f,.12f}, CabinLit);
    // Oversized painted cardboard helmet. One eye is glued on upside down.
    box(a.costume, {0,1.68f,0}, {.42f,.34f,.38f}, Sage);
    for (float side : {-1.f,1.f}) {
        box(a.costume, {side*.24f,2.13f,0}, {.037f,.24f,.037f}, CabinGreen);
        box(a.costume, {side*.24f,2.38f,0}, {.14f,.14f,.14f}, Ivory);
        box(a.costume, {side*.24f,2.38f+side*.048f,.145f}, {.066f,.068f,.015f}, Iron);
    }
    box(a.costume, {0,1.58f,.39f}, {.27f,.05f,.02f}, Iron);
    // The badge is visible on the rack and on the squad while disguised.
    box(a.costume, {0,1.28f,.33f}, {.025f,.11f,.015f}, RedRunner);
    box(a.costume, {0,1.1f,.34f}, {.14f,.11f,.018f}, Ivory);
    box(a.costume, {0,1.16f,.365f}, {.14f,.034f,.01f}, CargoTeal);
    for (auto mesh : {&a.generatorTruck,&a.truckWheel,&a.expoDish,&a.crystalWall,
                      &a.fieldLamp,&a.scoreSegment,&a.supplyCase,&a.costume,&a.planetBall}) finalizeProceduralMesh(*mesh);
}

void buildExpo(Assets& assets, Builder& b) {
    using namespace mission_detail::expo;
    auto map = std::make_shared<ArenaGeometry>();
    map->extent = {36,40};
    map->spawns[0] = {entryHall,0};
    b.beginMap(*map);
    const auto rect = [](float x, float z, float w, float d) {
        return Rect{316+(x-w)/scale,212.5f-(z+d)/scale,316+(x+w)/scale,212.5f-(z-d)/scale};
    };
    const auto solid = [&](float x,float z,float w,float d,float low,float high,Surface surface) {
        b.solid(rect(x,z,w,d),low,high,surface);
    };
    const auto block = [&](float x,float z,float w,float d,float low,float high,Surface surface) {
        b.box(rect(x,z,w,d),low,high,surface);
    };
    const auto surface = [&](float x,float z,float w,float d,float height,Surface mat) {
        b.floor(rect(x,z,w,d),mat,height);
    };
    surface(0,0,37,41,0,Meadow);
    surface(-19,0,5,38,.012f,Asphalt);
    surface(0,-35,34,3,.013f,Asphalt);
    surface(0,34,34,4,.013f,Asphalt);
    surface(28,0,5,34,.012f,Gravel);
    surface(0,-5,22,6,.023f,Pavers);
    surface(0,-22,12,10,.025f,Tile);
    surface(0,12,11,12,.027f,Grass);
    surface(26,22,8,7,.027f,Gravel);
    solid(0,-32,12,.22f,0,7,Brick);
    solid(0,-22,12,10,7,7.32f,Roof);
    for (float side : {-1.f,1.f}) {
        solid(side*12,-27.6f,.22f,4.4f,0,7,Brick);
        solid(side*12,-15.6f,.22f,3.6f,0,7,Brick);
        solid(side*12,-21.6f,.22f,2,3.8f,7,Brick);
        solid(side*7.25f,-12,4.8f,.23f,0,3.5f,Brick);
        solid(side*10.3f,-27,1.25f,3.6f,0,1.25f,CargoInset);
        solid(side*10.2f,11.5f,1.65f,6.8f,0,1.4f,Steel);
        solid(side*3.4f,26,.24f,.2f,0,6,Iron);
    }
    solid(0,26,5,.22f,4,8.2f,CargoInset);
    // Through booth. Both long sides are open, with a clear sight line to the score.
    solid(booth.x,booth.z,3.3f,1.85f,3.16f,3.43f,CabinGreen);
    for (float end : {-1.f,1.f}) {
        solid(booth.x+end*2.95f,booth.z,.12f,1.5f,0,3.16f,Brick);
    }
    // The planet exhibit and observatory wrap around the east sideline.
    solid(20,-6,.24f,4.5f,0,4.2f,CabinSlate);
    solid(15,-10.5f,5,.24f,0,4.2f,Brick);
    solid(15,-5,5.3f,5.7f,4.2f,4.46f,CabinSlate);
    solid(15,20,1.05f,1.05f,0,8,Steel);
    for (auto pos : lamps) solid(pos.x,pos.z,.14f,.14f,0,pos.y,Iron);
    b.beginDecoration();
    // Hall A. The two carpeted aisles lead from registration to the side exits.
    surface(0,-22,2.55f,9.86f,.035f,RedRunner);
    surface(0,-21.2f,12,1.46f,.04f,RedRunner);
    for (float sign : {-1.f,1.f}) {
        surface(sign*2.46f,-26.6f,.046f,3.91f,.042f,Brass);
        surface(sign*2.46f,-16,.046f,3.72f,.042f,Brass);
        surface(0,-21.2f+sign*1.4f,11.95f,.035f,.045f,Brass);
        // Vendor counters use the same footprints as the solid plinths.
        const auto color = sign < 0 ? CargoAmber : CargoTeal;
        block(sign*10.3f,-27,1.3f,3.62f,1.25f,1.35f,Ivory);
        for (float end : {-1.f,1.f})
            block(sign*11.3f,-27+end*3.4f,.065f,.065f,1.35f,4.18f,Steel);
        block(sign*10.3f,-27,1.3f,3.62f,3.9f,4.18f,CargoInset);
        block(sign*8.98f,-27,.03f,3.62f,3.93f,4.05f,color);
        block(sign*9.02f,-27,.03f,3.59f,.24f,.36f,color);
        block(sign*7,-12,.12f,.24f,3.5f,7,Steel);
        for (int i=0; i<5; ++i)
            block(sign*(8.6f+i*.7f),11.5f,.37f,6.9f,.35f+i*.52f,.52f+i*.52f,i%2 ? Steel : CabinGreen);
        block(sign*4.8f,25.7f,.078f,.04f,4.2f,8,CargoTeal);
        surface(sign*8,12,.085f,11,.036f,RoadLine);
    }
    // A suspended ringed planet and a foil satellite flank the main aisle.
    constexpr Vec3 planet{-6.3f,4.75f,-18.4f};
    block(planet.x,planet.z,.02f,.02f,5.85f,7,Iron);
    const auto latitude = [&](float h, float r, int i, int count) {
        const float angle = 2*pi*i/count;
        return planet + Vec3{r*std::cos(angle),h,r*std::sin(angle)};
    };
    const int sides = b.desktopDetail() ? 24 : 12;
    for (int i=0; i<sides; ++i) {
        constexpr float radii[]{0,.85f,1.25f,1.22f,.84f,0};
        constexpr float heights[]{-1.2f,-.91f,-.25f,.34f,.93f,1.2f};
        constexpr Surface bands[]{Terracotta,Brass,CabinCream,Amber,Brass};
        const auto point = [&](int row, int col) { return latitude(heights[row],radii[row],col,sides); };
        b.face({planet+Vec3{0,heights[0],0},point(1,i),point(1,i+1)},bands[0]);
        for (int j=1; j<4; ++j)
            b.quad({point(j,i+1),point(j,i),point(j+1,i),point(j+1,i+1)},bands[j]);
        b.face({point(4,i+1),point(4,i),planet+Vec3{0,heights[5],0}},bands[4]);
        const auto orbit = [&](int k, float r) {
            const auto offset = latitude(0,r,k,sides) - planet;
            return planet + Vec3{offset.x,.26f*offset.x-.16f*offset.z,offset.z};
        };
        const auto a=orbit(i,1.55f), r=orbit(i,2.22f), u=orbit(i+1,2.22f), v=orbit(i+1,1.55f);
        b.quad({a,r,u,v},Ivory);
        b.quad({v,u,r,a},Brass);
    }
    block(6.3f,-19,.02f,.02f,5.15f,7,Iron);
    block(6.3f,-19,.62f,.55f,3.82f,5.18f,Brass);
    block(6.3f,-19.61f,.4f,.09f,4.12f,4.88f,CargoInset);
    block(6.3f,-19.72f,.24f,.04f,4.28f,4.72f,CargoTeal);
    for (float sign : {-1.f,1.f}) {
        block(6.3f+sign*.76f,-19,.16f,.07f,4.42f,4.58f,Steel);
        for (int j=0; j<3; ++j) {
            const float x = 6.3f+sign*(1.17f+j*.58f);
            block(x,-19,.27f,.045f,3.89f,5.11f,ScoutWindow);
        }
    }
    // Draw the convention marquee in the same lettering as the HUD.
    block(0,-12,12,.3f,6.55f,7.06f,Steel);
    block(0,-12,7.05f,.16f,4.18f,6.58f,CargoInset);
    block(0,-12.19f,7.05f,.035f,4.18f,4.3f,CargoAmber);
    constexpr char title[] = "SPACE EXPO";
    constexpr float step = .215f, half = (6*(sizeof(title)-1)-1)*step*.5f;
    for (int letter = 0; title[letter]; ++letter) {
        const auto glyph = hud::glyph(title[letter]);
        for (int row = 0; row < 7; ++row) {
            const auto lit = [&](int col) { return col < 5 && (glyph[row] & (16 >> col)); };
            for (int i=0; i<5;) {
                if (!lit(i)) { ++i; continue; }
                const int start = i++;
                while (lit(i)) ++i;
                const float x = 6*step*letter - half;
                const float y = 6.32f - row * .263f;
                const float left = x + start * step, right = x + i * step;
                b.quad({Vec3{left,y,-12.19f}, {right,y,-12.19f},
                        {right,y-.264f,-12.19f}, {left,y-.264f,-12.19f}}, letter < 5 ? Ivory : CargoTeal);
            }
        }
    }
    for (int i=0; i<5; ++i) {
        block(0,-30+i*4,11.98f,.1f,6.54f,6.94f,Iron);
        block(0,-30+i*4,2.55f,.13f,6.46f,6.54f,CabinLit);
    }
    for(int i=0;i<12;++i) surface(0,1+i*2,8,.042f,.039f,RoadLine);
    // Open-bottom light gates keep the route to the booth and scout clear.
    for (float end : {-1.f, 1.f}) {
        const float z = field.z + end * endLine;
        const Surface color = end > 0 ? CargoTeal : CargoAmber;
        surface(0,z,goalHalfWidth,.16f,.048f,color);
        block(0,z,goalHalfWidth+.08f,.08f,2.75f,2.89f,color);
        for (float side : {-1.f, 1.f}) {
            block(side*goalHalfWidth,z,.082f,.08f,.04f,.36f,color);
            block(side*goalHalfWidth,z,.082f,.08f,2.43f,2.76f,color);
        }
    }
    for(int j=0; j<13; ++j) surface(-19,-31+j*5,.065f,1.32f,.017f,RoadLine);
    for(float x : {-22.f,-16.f}) surface(x,7,.09f,3.7f,.028f,CargoAmber);
    block(0,25.7f,4.86f,.03f,7.72f,7.9f,CargoTeal);
    for(auto p : lamps) block(p.x,p.z,1.34f,.19f,9.7f,10.87f,Steel);
    block(0,booth.z-1.86f,3.3f,.03f,3.19f,3.31f,Brass);
    for (float end : {-1.f, 1.f}) {
        block(end*2.72f,booth.z,.12f,.66f,1.04f,2.13f,Iron);
        for (int i=0; i<4; ++i)
            block(end*2.59f,booth.z,.016f,.52f,1.2f+.2f*i,1.26f+.2f*i,i == 3 ? CargoAmber : Steel);
        // Aisle arrows point toward the two unobstructed doors.
        const Vec3 tip{end*11.f,.056f,-21.2f};
        const Vec3 base = tip - Vec3{end*1.5f,0,0};
        b.face({tip,base+Vec3{0,0,end},base-Vec3{0,0,end}},RoadLine);
        surface(end*8.7f,-21.2f,.8f,.22f,.055f,RoadLine);
    }
    // A portable PA, a convention merchandise stand and the hanging planet exhibit.
    block(pa.x,pa.z,.5f,.35f,0,1.15f,Iron);
    block(pa.x,pa.z-.36f,.37f,.035f,.84f,1,CargoAmber);
    block(costumes.x,costumes.z,.95f,.32f,.48f,.64f,DarkWood);
    for (float side : {-1.f,1.f}) block(costumes.x+side*.77f,costumes.z,.04f,.04f,0,1.8f,Steel);
    for (int i=0;i<6;++i) {
        const float x = 11.f+i*1.52f, y = 2.4f+(i%3)*.32f, r = i==2 ? .63f : .32f;
        const auto col = i%3==0 ? Terracotta : i%3==1 ? Sage : Brass;
        b.round(316+x/scale,212.5f+7/scale,y-r,y,r*.42f/scale,r/scale,col);
        b.round(316+x/scale,212.5f+7/scale,y,y+r,r/scale,r*.42f/scale,col);
        block(x,-7,.012f,.012f,y+r,4.2f,Iron);
    }
    for (float x : {22.f,30.f}) {
        block(x,29,.12f,.12f,0,5,CabinCream);
        for (int j=0;j<4;++j) block(x-1.1f+j*.7f,29,.35f,.35f,4.45f,4.92f,j%2 ? RedRunner : Ivory);
    }
    b.beginBackdrop();
    for (int i=0; i<32; ++i) {
        const float t=i*pi/16, u=(i+1)*pi/16;
        const Vec3 lo{61*std::cos(t),-3,61*std::sin(t)}, hi{61*std::cos(u),-3,61*std::sin(u)};
        const Vec3 peak{72*std::cos(t+.1f),float(7+i*17%13),72*std::sin(t+.1f)};
        b.face({lo,peak,hi}, i%2 ? ForestSlope : MountainRock);
        if (b.desktopDetail()) pine(b,lo+Vec3{0,2.8f,0},float(5+i%4),PineShade,false);
    }
    b.finish();
    map->world.triangles.shrink_to_fit();
    navigation(*map,{36,40,40,-384,-567.5f},entryHall);
    map->navNodes.shrink_to_fit();
    map->gridLinks.shrink_to_fit();
    // Bake both routes, then gate edges through this one dynamic collider at runtime.
    map->partition = int(map->obstacles.size());
    map->obstacles.push_back({wall.x,wall.z,gateWidth,.24f,0,3.65f,0,1,0,true});
    map->obstacles.shrink_to_fit();
    const auto& gate = map->obstacles.back();
    const Bounds bounds{{gate.cx - gate.hw - .42f, -1, gate.cz - gate.hd - .42f},
                        {gate.cx + gate.hw + .42f, gate.maxY, gate.cz + gate.hd + .42f}};
    for (int i = 0; i < int(map->navNodes.size()); ++i) {
        auto& from = map->navNodes[i];
        for (uint32_t k = 0; k < from.count; ++k) {
            const int to = map->navDestination(i, from.first + k);
            float first = 0;
            const auto delta = map->navNodes[to].position - from.position;
            if (game_detail::intersects(from.position, delta, bounds, first, 1.f))
                from.partitionEdges |= uint8_t(1u << k);
        }
    }
    expoProps(assets,b);
    assets.expo = std::move(map);
}
