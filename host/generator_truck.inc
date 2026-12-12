// A Summit Valley electrical service pickup. The wheels share one mesh with
// its hub facing +X. Mirroring the pose keeps the left hubs facing outward.
void buildServiceWheel(Mesh& mesh, bool detailed, uint16_t rubber, uint16_t rim,
                       uint16_t hub, uint16_t recess, uint16_t tread) {
    using mission_detail::expo::tireRadius;
    MeshWriter w{mesh};
    const int count = detailed ? 24 : 12;
    const auto point = [count](int i, float x, float r) {
        const float a = (i % count) * (2 * pi / count);
        return Vec3{x, std::cos(a) * r, std::sin(a) * r};
    };
    for (int i = 0; i < count; ++i) {
        float x = -.142f, r = tireRadius;
        w.tri({x,0,0}, point(i+1,x,r), point(i,x,r), rubber);
        const auto band = [&](float next, float radius, uint16_t mat) {
            w.quad(point(i,x,r), point(i+1,x,r), point(i+1,next,radius), point(i,next,radius), mat);
            x = next;
            r = radius;
        };
        // One strip of repeating tread replaces six concentric bands of geometry.
        const size_t start = mesh.vertices.size();
        band(.126f, tireRadius, tread);
        if (detailed) {
            for (size_t k = 0; k < 4; ++k) {
                auto& v = mesh.vertices[start+k];
                v.u = k < 2 ? 0.f : 1.f;
                v.v = (i + (k == 1 || k == 2)) * .25f;
            }
        }
        band(.168f, .401f, rubber);
        band(.166f, .264f, rubber);
        band(.181f, .246f, rim);
        if (detailed) {
            band(.15f, .209f, rim);
            band(.127f, .169f, i % 3 ? recess : rim);
            band(.166f, .114f, rim);
            band(.185f, .088f, hub);
        }
        w.tri({x+.015f,0,0}, point(i,x,r), point(i+1,x,r), hub);
    }
}

void buildGeneratorTruck(Assets& assets, const Builder& b) {
    using namespace mission_detail::expo;
    const auto m = [&](Surface s) { return b.surfaceMat(s); };
    const bool detailed = b.desktopDetail();
    uint16_t green = m(WagonPaint), cream = m(Ivory), ochre = m(Brass), glass = m(CarGlass);
    const auto dark = m(Tire), steel = m(Steel), shadow = m(AlienMaw), amber = m(CargoAmber);
    const auto lamp = m(Amber), red = m(HeloCross);
    uint16_t tread = dark;
#ifndef ESP_PLATFORM
    if (detailed) {
        // Fine enamel grain and sun-bleached patches, sampled in truck space.
        const auto paint = [&](uint16_t base) {
            const auto id = campaignMaterial(assets, base);
            assets.materials[id].finish = Finish::Paint;
            pigmentTile(assets, id, [base](int x, int y) {
                const int worn = tileNoise(x, y, 64, 16) + int(grain(x, y)) / 3 - 9;
                return duskTint(base, worn, worn, worn);
            });
            return id;
        };
        green = paint(rgb(49, 132, 108));
        cream = paint(rgb(245, 224, 178));
        ochre = paint(rgb(231, 144, 47));
        glass = campaignMaterial(assets, rgb(93, 153, 171));
        assets.materials[glass].finish = Finish::Glass;
        assets.materials[glass].alpha = 115;
        assets.materials[glass].doubleSided = true;
        tread = campaignMaterial(assets, rgb(44,44,43));
        pigmentTile(assets, tread, [](int x, int y) {
            const int track = std::abs(x - 32);
            const bool groove = (track > 9 && track < 14) || ((y + track / 2) & 15) < 4;
            const int value = (groove ? 19 : 42) + int(grain(x, y)) / 3;
            return rgb(value, value, value+2);
        });
    }
#endif
    buildServiceWheel(assets.truckWheel, detailed, dark, steel, cream, shadow, tread);
    MeshWriter w{assets.generatorTruck};
    const auto box = [&](Vec3 center, Vec3 half, uint16_t mat) { w.box(center-half, center+half, mat); };

    // Octagonal horizontal sections give the cab a raked windshield and
    // let the hood roll over into the grille without square corners.
    const auto section = [](float y, float x, float rear, float nose, float bevel) {
        const float h = x - bevel, f = nose - bevel, r = rear + bevel;
        return std::array<Vec3,8>{{{-h,y,nose},{h,y,nose},{x,y,f},{x,y,r},
                                   {h,y,rear},{-h,y,rear},{-x,y,r},{-x,y,f}}};
    };
    const auto wrap = [&](const auto& lo, const auto& hi, uint16_t panel, uint16_t corner) {
        for (int i = 0; i < 8; ++i) {
            const int j = (i+1) % 8;
            w.quad(lo[i],lo[j],hi[j],hi[i],i % 2 ? corner : panel);
        }
    };
    const auto lid = [&](const auto& p, uint16_t mat) {
        w.quad(p[0],p[1],p[2],p[7],mat);
        w.quad(p[7],p[2],p[3],p[6],mat);
        w.quad(p[6],p[3],p[4],p[5],mat);
    };
    box({0,.462f,0}, {.72f,.107f,2.144f}, dark);
    box({0,.79f,0}, {.747f,.268f,2.151f}, green);
    box({0,.733f,0}, {.947f,.262f,.901f}, green);
    const auto belt = section(.982f,.97f,-2.172f,2.178f,.102f);
    const auto line = section(1.055f,.97f,-2.172f,2.178f,.102f);
    const auto deck = section(1.123f,.951f,-2.153f,2.169f,.102f);
    wrap(belt,line,cream,cream);
    wrap(line,deck,green,green);
    lid(deck,green);
    const auto hood = section(1.21f,.854f,.924f,2.10f,.098f);
    wrap(section(1.12f,.927f,.885f,2.166f,.102f),hood,green,green);
    lid(hood,green);
    const auto sill = section(1.215f,.919f,-.695f,1.024f,.085f);
    const auto header = section(1.827f,.81f,-.626f,.709f,.078f);
    wrap(section(1.12f,.948f,-.70f,1.03f,.087f),sill,green,green);
    wrap(sill,header,glass,cream);
    const auto roof = section(1.844f,.879f,-.70f,.81f,.102f);
    const auto crown = section(1.923f,.778f,-.622f,.706f,.118f);
    wrap(header,roof,dark,dark);
    wrap(roof,crown,cream,cream);
    lid(crown,cream);

    for (float side : {-1.f,1.f}) {
        for (float end : {-1.f,1.f}) {
            // Cut the arch out of the body rather than burying the tire.
            const int steps = detailed ? 10 : 5;
            const auto lip = [&](int k, float x, float r) {
                const float a = pi * k / steps;
                return Vec3{side*x,tireRadius+r*std::sin(a),end*axleOffset+r*std::cos(a)};
            };
            for (int i = 0; i < steps; ++i) {
                const int j = side > 0 ? i : i+1, k = side > 0 ? i+1 : i;
                const auto p = lip(j,1.024f,.512f), q = lip(k,1.024f,.512f);
                const Vec3 u{side*.97f,.984f,p.z}, v{side*.97f,.984f,q.z};
                w.quad(p,q,v,u,green);
                w.quad(p,lip(j,.74f,.512f),lip(k,.74f,.512f),q,dark);
                if (detailed)
                    w.quad(lip(j,1.032f,.498f),lip(k,1.032f,.498f),lip(k,1.026f,.538f),lip(j,1.026f,.538f),steel);
            }
            // Return the flared ends into the nose and sill.
            for (float edge : {-1.f,1.f}) {
                const float z = end*axleOffset + edge*.512f;
                const Vec3 p{side*1.024f,tireRadius,z}, q{side*.97f,.984f,z};
                const Vec3 u{side*.97f,tireRadius,z+edge*.052f}, v{side*.97f,.984f,u.z};
                if (side == edge) w.quad(u,p,q,v,green);
                else w.quad(p,u,v,q,green);
            }
            box({side*.838f,.723f,end*.917f},{.132f,.262f,.032f},green);
            box({side*.838f,.723f,end*2.058f},{.132f,.262f,.092f},green);
        }
        box({0,.499f,side*2.195f},{1.007f,.088f,.11f},steel);
        box({side*1.036f,1.447f,.654f},{.092f,.119f,.048f},dark);
        box({side*.965f,1.355f,.655f},{.09f,.018f,.023f},steel);
        const Vec3 rail{side*.925f,1.215f,-.45f}, post{side*.816f,1.827f,-.45f};
        const Vec3 trim{0,0,side*.043f};
        w.quad(rail+trim,rail-trim,post-trim,post+trim,cream);
        box({side*.86f,1.064f,-1.41f},{.073f,.155f,.712f},green);
        box({side*.862f,1.221f,-1.41f},{.084f,.023f,.712f},steel);
        box({side*.837f,.81f,-2.177f},{.075f,.143f,.032f},red);
        box({side*.35f,1.999f,.128f},{.19f,.056f,.081f},amber);
    }
    box({0,1.959f,.128f},{.559f,.037f,.103f},dark);
    box({0,.85f,2.18f},{.567f,.172f,.022f},shadow);
    box({0,.853f,-2.16f},{.72f,.174f,.029f},green);
    box({0,1.378f,-1.454f},{.67f,.259f,.574f},ochre);
    box({0,1.645f,-1.454f},{.702f,.036f,.595f},dark);
    box({0,1.398f,-2.034f},{.45f,.155f,.019f},shadow);
    if (!detailed) {
        for (float side : {-1.f,1.f})
            box({side*.74f,.87f,2.162f},{.136f,.109f,.031f},lamp);
        for (int i=-1; i<=1; ++i) {
            box({0,.854f+i*.086f,2.206f},{.543f,.014f,.012f},steel);
            box({0,1.398f+i*.083f,-2.056f},{.436f,.012f,.012f},steel);
        }
        return;
    }
#ifndef ESP_PLATFORM
    // Cab interior, lower dashboard and the seat backs visible through the glass.
    box({0,1.162f,.792f},{.801f,.122f,.131f},dark);
    box({0,1.862f,.05f},{.782f,.026f,.637f},dark);
    const auto lens = [&](Vec3 center, float radius, float depth, uint16_t bezel, uint16_t face) {
        const float sign = depth > 0 ? 1.f : -1.f;
        const auto edge = [&](int i, float r, float z) {
            const float t = (i % 12) * (pi / 6);
            return center + Vec3{r*std::cos(t),sign*r*std::sin(t),z};
        };
        for (int i=0; i<12; ++i) {
            const Vec3 p = edge(i,.79f*radius,depth), q = edge(i+1,.79f*radius,depth);
            w.quad(edge(i,radius,0),edge(i+1,radius,0),q,p,bezel);
            w.tri(p,q,center+Vec3{0,0,depth*1.17f},face);
        }
    };
    for (int i=-2; i<=2; ++i) {
        box({0,.842f+i*.062f,2.209f},{.54f,.012f,.014f},steel);
        box({-.11f,1.389f+i*.054f,-2.057f},{.313f,.01f,.015f},steel);
    }
    box({0,.839f,2.231f},{.093f,.059f,.013f},ochre);
    box({0,.503f,2.311f},{.17f,.055f,.01f},cream);
    box({0,.502f,-2.311f},{.17f,.056f,.01f},cream);
    for (float side : {-1.f,1.f}) {
        // Round sealed beams, corner lamps and bumper overriders.
        box({side*.74f,.836f,2.158f},{.173f,.154f,.03f},green);
        lens({side*.743f,.853f,2.189f},.139f,.058f,steel,lamp);
        box({side*.746f,.626f,2.177f},{.105f,.032f,.032f},amber);
        box({side*.901f,1.157f,1.504f},{.018f,.019f,.498f},steel);
        box({side*.473f,.496f,2.216f},{.059f,.126f,.113f},dark);
        box({side*.446f,1.216f,1.258f},{.185f,.008f,.081f},dark);
        for (int i=-2; i<=2; ++i)
            box({side*.446f,1.227f,1.258f+i*.033f},{.182f,.007f,.007f},green);
        box({side*.416f,1.317f,-.27f},{.293f,.211f,.109f},dark);
        box({side*.416f,1.578f,-.279f},{.168f,.103f,.073f},dark);
        box({side*1.036f,1.451f,.602f},{.075f,.093f,.005f},steel);
        // Glazing seals and wipers sit on the sloped windscreen.
        const auto screen = [&](float x, float t) {
            return Vec3{side*.366f+x,1.215f+t*.612f,1.03f-t*.315f};
        };
        w.quad(screen(-.30f,.012f),screen(.31f,.093f),screen(.31f,.117f),screen(-.30f,.036f),dark);
        // Separate the doors from the bed. The running boards sit between the arches.
        box({side*.983f,.432f,.022f},{.116f,.04f,.804f},dark);
        box({side*1.099f,.446f,.022f},{.008f,.021f,.796f},steel);
        box({side*.957f,.746f,.106f},{.023f,.235f,.755f},green);
        for (float z : {-.622f,.841f}) box({side*.983f,.752f,z},{.004f,.235f,.008f},dark);
        box({side*.989f,.921f,-.439f},{.015f,.022f,.096f},steel);
        // Two-tone utility insignia with an inset lightning bolt.
        const auto badge = [&](float x,float y,float z) { return Vec3{side*x,.749f+y,.145f+side*z}; };
        const Vec3 a = badge(.985f,0,.202f), b0 = badge(.985f,.176f,0);
        const Vec3 c = badge(.985f,0,-.202f), d = badge(.985f,-.176f,0);
        w.quad(a,d,c,b0,cream);
        w.tri(badge(.99f,.142f,-.066f),badge(.99f,-.021f,.070f),badge(.99f,-.021f,-.022f),green);
        w.tri(badge(.99f,-.142f,.066f),badge(.99f,.021f,-.070f),badge(.99f,.021f,.022f),green);
        // Solid axle, frame rails, two leaves and mud flaps.
        box({side*.503f,.346f,0},{.058f,.076f,1.944f},dark);
        for (float end : {-1.f,1.f}) {
            box({side*.707f,.447f,end*axleOffset},{.153f,.076f,.079f},dark);
            box({side*.687f,.329f,end*axleOffset},{.038f,.022f,.408f},steel);
            box({side*.687f,.298f,end*axleOffset},{.037f,.014f,.306f},dark);
            box({side*.89f,.36f,end*axleOffset-.526f},{.164f,.161f,.023f},dark);
        }
        // Shoulder rails, reinforced generator cage and vented access panels.
        box({side*.639f,1.398f,-1.454f},{.04f,.31f,.602f},dark);
        box({side*.633f,1.714f,-1.454f},{.039f,.031f,.607f},steel);
        for (float z : {-2.048f,-.86f})
            box({side*.683f,1.408f,z},{.035f,.313f,.035f},steel);
        box({side*.678f,1.421f,-1.454f},{.013f,.14f,.413f},dark);
        for (int i=-4; i<=4; ++i)
            box({side*.701f,1.419f,-1.454f+.087f*i},{.014f,.124f,.019f},ochre);
        box({side*.941f,1.157f,-1.411f},{.008f,.043f,.665f},cream);
        box({side*.842f,.798f,-2.169f},{.112f,.179f,.049f},dark);
        lens({side*.843f,.883f,-2.223f},.077f,-.032f,steel,red);
        lens({side*.843f,.718f,-2.223f},.061f,-.024f,steel,amber);
        box({side*.803f,.498f,-2.291f},{.13f,.038f,.024f},dark);
    }
    // Meter stack, high-voltage port, and chevrons facing the chase camera.
    box({.357f,1.392f,-2.06f},{.111f,.147f,.02f},steel);
    lens({.356f,1.444f,-2.085f},.074f,-.021f,dark,m(CargoTeal));
    box({.357f,1.316f,-2.086f},{.071f,.02f,.008f},dark);
    box({0,.817f,-2.197f},{.707f,.098f,.012f},ochre);
    for (int i=-4; i<=4; ++i) {
        const float x = i*.143f, offset = i < 0 ? .073f : -.073f;
        w.quad({x,.73f,-2.212f},{x+offset,.904f,-2.212f},
               {x+offset+.069f,.904f,-2.212f},{x+.069f,.73f,-2.212f},cream);
    }
    mapCampaignSurface(assets.generatorTruck, .86f);
#endif
}
