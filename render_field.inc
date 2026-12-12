    void drawPulseGear(const Snapshot& s, Transform pose, float spin, MeshSpace space) {
        const bool first = space == MeshSpace::View;
        submit(assets.alienRayGun, s, pose, space, nullptr, 0, true, nullptr, nullptr, nullptr, false, first);
        const auto axis = pose.origin + pose.y * rayBoreHeight;
        const auto right = pose.x * std::cos(spin) + pose.y * std::sin(spin);
        pose.y = pose.y * std::cos(spin) - pose.x * std::sin(spin);
        pose.x = right;
        pose.origin = axis - pose.y * rayBoreHeight;
        submit(assets.alienRayRings, s, pose, space, nullptr, 0, true, nullptr, nullptr, nullptr, false, first);
    }

    void drawFieldObjects(const Snapshot& s) {
        using namespace mission_detail::expo;
        const auto& m = *s.mission;
        const int seat = campaignSeat(s);
        const float time = float(s.realTime);
        const auto object = [&](const Mesh& mesh, const Transform& frame, float radius) {
            const Vec3 bounds{radius,radius,radius};
            if (mesh.triangles.empty() || !view.sees({frame.origin-bounds,frame.origin+bounds})) return;
            meshLight = standing(frame.origin);
            submit(mesh,s,frame,MeshSpace::World);
        };
        for (int i=0; i<m.caseCount; ++i)
            object(assets.supplyCase,orientation(m.cases[i],0,0,0),1);
        for (const auto& d : m.salvage) {
            if (!d.life || (d.claims & (1 << seat)) || length(d.position-s.camera.position)>23.f) continue;
            const Vec3 pos = d.position + Vec3{0,.62f+.09f*std::sin(time*3),0};
            if (!view.sees({pos-Vec3{1,1,1},pos+Vec3{1,1,1}})) continue;
            meshLight = 245;
            drawPulseGear(s,orientation(pos,time*.95f,0,.45f),time*5,MeshSpace::World);
        }
#ifdef FOD_LOCAL_DUEL
        if (s.campaignSeat >= 0 && s.rival.visible && m.field[1-seat].gear.equipped) {
            const auto pose = orientation(s.rival.position,s.rival.yaw,0,0);
            drawPulseGear(s,orientation(pose({.24f,1.22f,.28f}),s.rival.yaw,0,0),time*4,MeshSpace::World);
        }
#endif
        if (m.scene()!=ArenaScene::Expo) return;
        const auto& c = m.expo;
        const auto truck = orientation(c.truck + Vec3{0,.017f*std::sin(c.wheel*2),0},c.yaw,0,0);
        object(assets.generatorTruck, truck, 3);
        for (float side : {-1.f,1.f}) for (float end : {-1.f,1.f})
            object(assets.truckWheel, orientation(truck({side*.93f,.46f,end*1.46f}),c.yaw,c.wheel,0),.65f);
        object(assets.expoDish, orientation(dish+Vec3{0,8,0},c.rotation,-.57f,0),7);
        if (!c.open || c.fracture>0) {
            auto t = orientation(wall,0,0,0);
            t.y *= c.open ? c.fracture : 1.f;
            object(assets.crystalWall,t,5);
        }
        if (!c.triedCostumes) {
            for (float i : {-1.f,1.f}) object(assets.costume,orientation(costumes+Vec3{i*.46f,-.58f,0},pi,0,i*.07f),3);
        } else if (c.costumeTime > 0) {
            const auto hat = [&](const Actor& actor) {
                object(assets.costume,orientation(actor.position,actor.yaw,0,.06f*std::sin(time*5)),3);
            };
            if (m.actors[0].active) hat(m.actors[0].actor);
            if (s.rival.visible) hat(s.rival);
            if (c.costumeTime < disguise::arrival && c.costumeTime > disguise::reveal) {
                const Vec3 scanner = disguise::scanner + Vec3{0,.12f*std::sin(time*6),0};
                object(assets.alienDrone,orientation(scanner,pi,0,0),2);
            }
        }
        if (!c.powered) return;
        for (const auto& p : lamps) object(assets.fieldLamp,orientation(p,0,0,0),2);
        // Seven segments read from the booth on the south sideline.
        constexpr uint8_t digits[]{0x3f,0x06,0x5b,0x4f};
        const auto digit = [&](float x, int number) {
            constexpr float dx[]{0,.69f,.69f,0,-.69f,-.69f,0};
            constexpr float dy[]{1.36f,.68f,-.68f,-1.36f,-.68f,.68f,0};
            for (int j=0;j<7;++j) if (digits[number & 3] & (1<<j))
                object(assets.scoreSegment,orientation(board+Vec3{x+dx[j],dy[j],-.34f},0,0,dx[j]?pi/2:0),1);
        };
        digit(-1.25f,0);
        digit(1.25f,c.replies);
    }

    void fieldEffects(const Snapshot& s, float time) {
        using namespace mission_detail::expo;
        const auto& m = *s.mission;
        for (size_t i = MissionSnapshot::firstAlien; i < m.actors.size(); ++i) if (m.lift[i] > 0) {
            const auto at = m.actors[i].actor.position;
            drawObjectiveRing(at+Vec3{0,.06f,0},1.f,tractorViolet.halo,205,true);
            drawEnergyOrb(at+Vec3{0,1+m.lift[i],0},1.1f,.26f,tractorViolet);
        }
        if (m.scene()!=ArenaScene::Expo) return;
        const auto& c = m.expo;
        if (c.fracture>0) for (int i=0;i<12;++i) {
            const auto p = wall + Vec3{(i-5.5f)*.4f,c.fracture*(1+i%3),std::sin(float(i)*6.9f)*(1-c.fracture)};
            drawEnergyOrb(p,.21f,c.fracture,tractorViolet);
        }
        if (c.costumeTime > disguise::protest && c.costumeTime < disguise::arrival) {
            const Vec3 scanner = disguise::scanner + Vec3{0,.12f*std::sin(time*6),0};
            drawMissionTracer({scanner,s.player.position+Vec3{0,1,0},.85f,0x47ff,TracerStyle::Scanner},time);
        }
        if (!c.powered) {
            drawObjectiveRing(bay,4.f,rgb(255,192,64),205,true);
            return;
        }
        for (const auto& light : lamps)
            drawGlowDisc(light,.95f,rgb(255,254,217),rgb(254,206,120),.62f,true);
        if (m.operation.stage == OperationStage::ExpoTransmit) {
            drawEnergyOrb(ridge+Vec3{0,6,0},1.2f,.94f,tractorCyan);
            if (m.operation.lock > 0)
                drawMissionTracer({dish+Vec3{0,9,0},fleetTransform(m,0,time).origin,.9f,0x4fff,TracerStyle::ShieldLink},time);
        }
    }
