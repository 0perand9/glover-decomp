only the object they belong to changed. */
f32 func_8015B524(Vec3f *arg0, Poly **arg1, Actor **arg2, Ctx *arg3) {
    Vec3f sp10;
    Vec3f sp20;
    Ent *ent;
    Actor *actor;
    Poly *poly;
    f32 dist;
    f32 best;
    u32 i;

    best = D_80107160;
    sp20 = *arg0;
    *arg1 = NULL;
    *arg2 = NULL;
    if (arg3 != NULL) {
        poly = arg3->unk000;
        if (poly != NULL && poly->unk04 >= D_80107164 && arg0->y >= arg3->unk014) {
            *arg1 = poly;
            *arg2 = arg3->unk178;
            return arg0->y - arg3->unk014;
        }
    }

    for (ent = D_8026A058.unk08; ent != &D_8026A058; ent = ent->unk08) {
        func_80149428(&sp10, arg0, &ent->unk34);
        if (sp10.x * sp10.x + sp10.z * sp10.z > ent->unk30 * ent->unk30) {
            continue;
        }
        if (arg0->y - ent->unk34.y - ent->unk30 > best) {
            continue;
        }
        for (i = 0; i < ((MeshA *)ent->unkC8)->unk0C->unk14->unk00; i++) {
            dist = func_8015B878(arg0, &ent->unkE0[i], (f32 *)&sp20, best);
            if (dist != D_8010716C) {
                best = dist;
                *arg1 = &ent->unkE0[i];
            }
        }
    }

    for (actor = D_802904D4.unk000; actor != &D_802904D4; actor = actor->unk000) {
        if (actor->unk014 & 0x84) {
            continue;
        }
        if (arg0->y - actor->unk0B4.y - actor->unk0B0 > best) {
            continue;
        }
        func_80149428(&sp10, arg0, &actor->unk0B4);
        if (sp10.x * sp10.x + sp10.z * sp10.z > actor->unk0B0 * actor->unk0B0) {
            continue;
        }
        if (actor->unk06E < D_802004E0) {
            func_8017D7B8(actor);
        }
        for (i = 0; i < actor->unk148->unk0C->unk14->unk00; i++) {
            dist = func_8015B878(arg0, &actor->unk160[i], (f32 *)&sp20, best);
            if (dist != D_80107170) {
                best = dist;
                *arg1 = &actor->unk160[i];
                *arg2 = actor;
            }
        }
    }

    dist = D_80107178;
    if (best != D_80107174) {
        dist = best;
    }
    return dist;
}