/* WORK IN PROGRESS func_80158F84 (src/code_80155B90.c): first full decode,
 * 2130/2408 LCS (built 2412 insns). Needs func_80158D44 declared __inline
 * (it is open-coded at 0x80159860) and the ActCol/ActStats members already in
 * the tree. Superseded by a later file if one exists. */
#define MIN(a, b) ((a) < (b) ? (a) : (b))

struct PlatSpin {
    /* 0x00 */ u8    pad00[4];
    /* 0x04 */ s8    unk04[3];
    /* 0x07 */ u8    pad07[0x19];
    /* 0x20 */ s32   unk20;
    /* 0x24 */ u8    pad24[0x18];
    /* 0x3C */ f32   unk3C;
    /* 0x40 */ u8    pad40[0x10];
    /* 0x50 */ Vec3f unk50;
    /* 0x5C */ u8    pad5C[0x14];
    /* 0x70 */ f32   unk70;
};
struct PlatPath {
    /* 0x00 */ u8  pad00[0x50];
    /* 0x50 */ s16 unk50;
};
struct PlatCrumb {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
};
struct PlatPush {
    /* 0x00 */ s8  unk00[3];
    /* 0x03 */ u8  pad03;
    /* 0x04 */ f32 unk04;
};
typedef struct SurfType {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ f32 unk04;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
} SurfType;
extern SurfType D_801ED74C[];
extern s16 D_801E7620;
extern s32 D_80297910;
extern u32 D_801ED8D4;
extern u32 D_801ED8D8;
extern u32 D_801ED8DC;
extern s32 D_801ED8E0;
extern u8 D_801ED684;
extern Poly *D_8028F880[4];
extern Vec3f D_8028F890;
extern Poly *D_8028F89C;
extern Vec3f D_8028F8A0;
extern Vec3f D_8028F8B0;
extern Poly *D_8028F8BC;
extern f32 D_8028F8C0;
extern f32 D_8028F8C4;
extern Vec3f D_8028F8C8;
void func_801B48DC(f32 y, Actor *a, Vec3f *dir, s16 flag);
void func_801B52BC(f32 x, f32 y, f32 z, f32 arg3, s32 count, Vec3f *dir, s32 arg6, s16 arg7);
void func_801B3408(void);
s32 func_8016225C(Actor *arg0, Plat *arg1);
void func_8015CE38(Vec3f *arg0, Plat *arg1, Vec3f *arg2, s32 arg3);
void func_801489F0(Quat *dst, Quat *src);

#define PDOT(v, p) ((v)->x * (p)->unk00 + (v)->y * (p)->unk04 + (v)->z * (p)->unk08)

s32 func_80158F84(Actor *a, Poly *p, Plat *plat) {
    Vec3f pos;
    Vec3f proj;
    Vec3f hit;
    Vec3f sp50;
    Vec3f refl[10];
    Vec3f spD8;
    Vec3f spE8;
    Vec3f spF8;
    Vec3f sp108;
    Vec3f sp118;
    Vec3f sp128;
    u32 others[3];
    Quat sp148;
    Quat sp158;
    Quat sp168;
    Vec3f *n;
    s32 i;
    s32 res;
    s32 bounced;
    s32 onTop;
    u32 k;
    u32 m;
    u32 axis;
    f32 d;
    f32 r;
    f32 u;
    f32 v;
    f32 s;
    f32 t;
    f32 dist;
    f32 dv;
    f32 len;
    f32 spd;
    f32 ang;

    res = 0;
    bounced = 0;
    if (p->unk6C == 0.0f && p->unk70 == 0.0f) {
        return 0;
    }
    if (p->unk64 == 0.0f && p->unk68 == 0.0f) {
        return 0;
    }
    n = (Vec3f *)p;
    for (i = a->unkD8->unk18B - 1; i >= 0; i--) {
        if (a->unkD8->unk058[i].flags & 4) {
            continue;
        }
        if (res & 2) {
            return res;
        }
        if (bounced) {
            a->unk58 = sp118;
        }
        pos = D_801ED6EC[i];
        d = -(pos.x * n->x + pos.y * n->y + pos.z * n->z + p->unk0C);
        r = a->unkD8->unk058[i].unk18;
        if (d > 0.0f) {
            if (-(a->unk40.x * n->x + a->unk40.y * n->y + a->unk40.z * n->z + p->unk0C) > 0.0f) {
                continue;
            }
            axis = 0;
            while (d > 0.0f) {
                func_80149398(&pos, &pos, 0.9f, &a->unk40, 0.1f);
                d = -(pos.x * n->x + pos.y * n->y + pos.z * n->z + p->unk0C);
                if (++axis == 20) {
                    pos = a->unk40;
                    d = -(pos.x * n->x + pos.y * n->y + pos.z * n->z + p->unk0C);
                    break;
                }
            }
        }
        if (r < -d) {
            continue;
        }
        func_80148CC8(&proj, &pos, n, d);
        u = (&proj.x)[p->unk75] - p->unk10[p->unk75];
        v = (&proj.x)[p->unk76] - p->unk10[p->unk76];
        t = -1.0f;
        if (p->unk64 == 0.0f) {
            s = u / p->unk68;
            if (s >= -0.001 && s <= 1.001) {
                t = (v - s * p->unk70) / p->unk6C;
            }
        } else {
            s = (v * p->unk64 - u * p->unk6C) / (p->unk70 * p->unk64 - p->unk68 * p->unk6C);
            if (s >= -0.001 && s <= 1.001) {
                t = (u - s * p->unk68) / p->unk64;
            }
        }
        if (t < -0.001 || t + s > 1.001) {
            dist = func_80158DC4(&pos, p, r, &hit);
            if (dist == 0.0f) {
                continue;
            }
            if (n->y > 0.2 && a->unk58.y < 0.0f) {
                a->unkD8->unk18A |= 2;
            } else {
                a->unkD8->unk18A |= 4;
            }
            D_8028F890 = hit;
            D_8028F8C0 = dist;
            D_8028F8BC = p;
            D_8028F89C = NULL;
            D_801ED8DC = i;
            if (plat != NULL && plat->unk38 != NULL && plat->unk38->unk50 == -3 && a->unk20 == 2) {
                if (D_801E7530[0].unk01 == 0x13) {
                    func_80178134(0x6E, &a->unk34, 100, 0x80);
                } else if (D_801E7530[0].unk01 == 0x28) {
                    func_801AA8D4(a);
                    a->unk24 = 1;
                }
                if (a != &D_8029F978) {
                    a->unk20 = 4;
                }
                plat->unk38->unk50 = 1;
                plat->unk78 = 2;
            }
            if (a->unk28 & 0x80) {
                a->unk24 = 1;
                res |= 1;
            }
            bounced = 0;
        } else {
            dist = func_80158DC4(&D_8028F8A0, p, r, &hit);
            if (dist != 0.0f) {
                D_8028F890 = hit;
                D_8028F8C0 = dist;
                D_8028F8BC = p;
                D_801ED8DC = i;
                if (D_8028F89C == NULL || p->unk04 < D_8028F89C->unk04) {
                    D_8028F89C = p;
                }
            }
            a->unkD8->unk000[D_801ED8D4] = p;
            a->unkD8->unk18A |= 1;
            a->unkD8->unk010[D_801ED8D4] = proj;
            a->unkD8->unk040[D_801ED8D4] = i;
            if (n->y > 0.0f) {
                a->unkD8->unk054[D_801ED8D4] = 1;
            }
            D_801ED8D4++;
            if (D_801ED8D4 == 4) {
                res |= 2;
            }
            if (D_801ED684 != 0) {
                if (a == &D_8028F8E0) {
                    D_8028F9C8.unk188[D_801ED8D4 - 1] = -d;
                }
                return res;
            }
            func_80148CC8(&a->unk34, &proj, n, r);
            VSUB(&a->unk34, &a->unk34, &D_801ED68C[i]);
            if (a->unk28 & 0x80) {
                a->unk24 = 1;
                bounced = 0;
                res |= 1;
            } else {
                refl[D_801ED8D8] = a->unk58;
                if (plat != NULL) {
                    refl[D_801ED8D8].x -= plat->act.unk58.x;
                    refl[D_801ED8D8].y -= plat->act.unk58.y;
                    refl[D_801ED8D8].z -= plat->act.unk58.z;
                }
                func_80158D44(&refl[D_801ED8D8], n);
                if (D_8028F8C0 == 0.0f && ABS(a->unk58.y) < 2.0 && a->unk58.y < 0.0f) {
                    refl[D_801ED8D8].y = 0.0f;
                }
                bounced = 1;
                if ((a->unk28 & 1) && ABS(a->unk58.y) < D_801ED680 && a->unk74 < D_801ED680 * 2) {
                    bounced = 0;
                } else {
                    if (D_8028F880[0] != NULL) {
                        for (axis = 0; axis < 4; axis++) {
                            if (D_8028F880[axis] == p) {
                                if (a->unkD8->unk044[axis] > 0) {
                                    bounced = 0;
                                }
                            }
                        }
                    }
                    spD8 = a->unk58;
                    func_80149568(&spD8);
                    dv = spD8.x * n->x + spD8.y * n->y + spD8.z * n->z;
                    if (dv > -0.3) {
                        bounced = 0;
                    } else if (dv > -0.8) {
                        if (a->unkD0->unk20 <= 0.0f) {
                            bounced = 0;
                        } else if (a->unkD8->unk188 != 0) {
                            bounced = 0;
                        }
                    }
                }
                if (bounced == 1) {
                    if (p->unk74 == 5) {
                        func_801B48DC(pos.y + d + 2.0f, a, (Vec3f *)p, 1);
                    }
                    if (p->unk74 == 0xC) {
                        res |= 4;
                        func_801B52BC(proj.x + p->unk00, proj.y + p->unk04, proj.z + p->unk08,
                                      MIN(MAX(ABS(PDOT(&a->unk58, p)) / 4.0f, 1.0f), 5.0f), 2, (Vec3f *)p,
                                      D_80297910, 0x800);
                    }
                    if (a->unkD0->unk30 != 0.0f && !(a->unk28 & 0x2000000)) {
                        func_801B10B8(a, n, -(a->unk58.x * n->x + a->unk58.y * n->y + a->unk58.z * n->z) / 25.0f,
                                      a->unkD0->unk30);
                    }
                    if (plat != NULL) {
                        if (plat->unk14 & 0x200) {
                            func_8015CE38(&D_8028F8C8, plat, &a->unk34, 0);
                        }
                        for (k = 0; k < 3; k++) {
                            if ((&plat->unk74)[k] != 0) {
                                func_80178134(0x12, &a->unk34, 100, func_80147000(0x32) + 100);
                                (&refl[D_801ED8D8].x)[k] *= plat->unk70;
                            }
                        }
                    }
                    if (a->unkD0->unk20 >= 0.0f) {
                        sp118 = refl[D_801ED8D8];
                        sp118.x *= a->unk74 * D_801ED74C[p->unk74].unk04;
                        sp118.y *= a->unk74 * D_801ED74C[p->unk74].unk04;
                        sp118.z *= a->unk74 * D_801ED74C[p->unk74].unk04;
                        a->unkD8->unk054[D_801ED8D4 - 1] = 0;
                        func_80148D0C(&D_8028F8B0, &refl[D_801ED8D8], D_801ED74C[p->unk74].unk04);
                        D_801ED8D8++;
                        D_801ED8E0++;
                    } else {
                        bounced = 0;
                        D_801ED8E0++;
                    }
                }
                if (bounced == 0 || a->unkD0->unk20 <= 0.0f) {
                    if (p->unk74 == 5) {
                        func_801B614C(&pos, &a->unk58, plat, pos.y + d + 2.0f, D_8028F8C4, (Quat *)p);
                    }
                    if (p->unk74 == 0xC) {
                        dv = PDOT(&a->unk58, p);
                        if (dv < -0.5) {
                            res |= 4;
                            func_801B52BC(proj.x + p->unk00, proj.y + p->unk04, proj.z + p->unk08,
                                          MIN(MAX(ABS(dv) / 4.0f, 1.0f), 5.0f), 1, (Vec3f *)p, D_80297910, 0x800);
                        }
                    }
                    if (p->unk04 > 0.3 || (a->unk28 & 0x8000)) {
                        a->unkD8->unk178 = plat;
                    }
                }
            }
        }
        if (a == &D_8029F978 && D_8029F468.unk1F == 6 && D_802902D8.unkDC->unk02 != 0x41 && D_801E7620 == 0) {
            VSUB(&sp128, &a->unk34, &a->unk40);
            spd = ABS(PDOT(&sp128, p));
            spd = MAX(spd, ABS(PDOT(&a->unk58, p)));
            if (D_801ED74C[p->unk74].unk14 < spd ||
                (D_801ED74C[p->unk74].unk14 < a->unk74 && D_801ED74C[p->unk74].unk14 / 1.5 < spd)) {
                func_801B3408();
                res |= 1;
                break;
            }
        }
        func_8015C1D4((Obj *)a);
        if (p->unk74 == 6) {
            if (a->unk28 & 0x400000) {
                a->unk24 = 1;
                if (a == &D_8029F978) {
                    func_801B0DDC();
                    res |= 1;
                    break;
                }
                if (a == &D_802902D8) {
                    func_801743A8(0, -1);
                    break;
                }
                if (a->unkD4->unk02 != -1) {
                    func_80195D50(&D_802996E8[a->unkD4->unk02]);
                    break;
                }
                goto plat_part;
            }
        }
        if (p->unk74 == 9) {
            if (a == &D_802902D8 ||
                (a == &D_8029F978 && D_8029F978.unk2C == &D_802902D8 && D_8028FBD8.unk23 == 0)) {
                func_801743A8(0, 1);
                break;
            }
        }
    plat_part:
        if (plat == NULL) {
            continue;
        }
        if ((plat->unk14 & 0x100) && (a->unk28 & 0x200)) {
            if (a->unk74 > 1.0f || (a->unk20 == 0x10 && i != 0)) {
                plat->unk14 |= 2;
            }
        }
        if ((plat->unk14 & 0x40000) && a == &D_8029F978 && D_8029F468.unk1F == 1 && a->unk74 > 6.0f) {
            if (a->unk2C == NULL || (a->unk2C == &D_802902D8 && D_8028FBD8.unk23 != 0)) {
                plat->unk14 |= 2;
            }
        }
        if ((a->unk28 & 0x400) && (plat->act.unk28 & 0x400)) {
            a->unkD8->unk178 = plat;
        }
        a->unkD8->unk180 = plat;
        if (plat->unk14 & 8) {
            a->unkD4->unk0B = 1;
        }
        if (plat->unk14 & 0x4000) {
            if (a == &D_802902D8) {
                func_801743A8(1, 1);
                res |= 1;
                break;
            }
            if (a == &D_8029F978) {
                func_801B0DDC();
                res |= 1;
                break;
            }
        }
        if (func_8016225C(a, plat) != 0) {
            bounced = 0;
            res |= 1;
            break;
        }
        if (plat->unk3C != NULL && plat->unk3C->unk02 > 0 && plat->unk3C->unk00 == 0 &&
            !(a->unk28 & 0x40000000)) {
            plat->unk3C->unk00 = 1;
        }
        if (plat != NULL && plat->unk38 != NULL && plat->unk38->unk50 == -3 && a->unk20 == 2) {
            if (D_801E7530[0].unk01 == 0x13) {
                func_80178134(0x6E, &a->unk34, 100, 0x80);
            } else if (D_801E7530[0].unk01 == 0x28) {
                func_801AA8D4(a);
                a->unk24 = 1;
            }
            if (a != &D_8029F978) {
                a->unk20 = 4;
            }
            plat->unk38->unk50 = 1;
            plat->unk78 = 2;
        }
        if (plat->unk2C != NULL) {
            spE8 = plat->unk2C->unk50;
            axis = 0;
            m = 0;
            for (k = 0; k < 3; k++) {
                if (plat->unk2C->unk04[k] != 0) {
                    axis = k;
                } else {
                    others[m++] = k;
                }
            }
        }
        if (a->unkD0->unk00 != 0.0f) {
            if (plat->unk40 != NULL && plat->unk40->unk04 != 0.0f && !(a->unk28 & 0x40000000) &&
                !(a == &D_802902D8 &&
                  (D_802902D8.unkD4->unk04 == 3 || D_802902D8.unkD4->unk04 == 5 || D_802902D8.unkD4->unk04 == 0xB))) {
                VSUB(&spF8, &a->unk58, &plat->act.unk58);
                onTop = 0;
                if (a->unkD8->unk178 == plat || a->unkD8->unk17C == plat) {
                    onTop = 1;
                    if (plat->act.unk58.y <= 0.0f) {
                        spF8.y = -D_801ED680;
                    } else {
                        spF8.y = -plat->act.unk58.y - D_801ED680;
                    }
                    if ((plat->act.unk28 & 0x200000) && (a->unk28 & 0x200000)) {
                        onTop = 0;
                        if (a->unkD4->unk09 != 0) {
                            spF8.y = spF8.y / 2.0f;
                        } else {
                            plat->act.unk58.y *= 0.9;
                            spF8.y /= 1.2;
                        }
                    }
                }
                spF8.x *= a->unkD0->unk00 / plat->unk40->unk04;
                spF8.y *= a->unkD0->unk00 / plat->unk40->unk04;
                spF8.z *= a->unkD0->unk00 / plat->unk40->unk04;
                if (!onTop) {
                    len = -(n->x * spF8.x + n->y * spF8.y + n->z * spF8.z) - 0.2;
                } else {
                    len = -spF8.y;
                }
                if (len > 0.0f) {
                    sp50 = *n;
                    sp50.x *= -len;
                    sp50.y *= -len;
                    sp50.z *= -len;
                    for (k = 0; k < 3; k++) {
                        if (plat->unk40->unk00[k] == 0) {
                            (&sp50.x)[k] = 0.0f;
                        }
                    }
                    VADD(&plat->act.unk58, &plat->act.unk58, &sp50);
                    plat->act.unk74 = sqrtf(plat->act.unk58.x * plat->act.unk58.x + plat->act.unk58.y * plat->act.unk58.y +
                                            plat->act.unk58.z * plat->act.unk58.z);
                    if (plat->unk1C < plat->act.unk74) {
                        plat->act.unk58.x *= plat->unk1C / plat->act.unk74;
                        plat->act.unk58.y *= plat->unk1C / plat->act.unk74;
                        plat->act.unk58.z *= plat->unk1C / plat->act.unk74;
                        plat->act.unk74 = plat->unk1C;
                    }
                }
            }
            if (plat->unk14 & 0x10000) {
                func_80149428(&sp108, &a->unk34, &plat->act.unk34);
                len = sqrtf(sp108.x * sp108.x + sp108.z * sp108.z);
                if (len != 0.0f) {
                    sp148.xyz.z = sp108.x / len;
                    sp148.xyz.x = -sp108.z / len;
                    sp148.xyz.y = 0.0f;
                    sp148.w = a->unkD0->unk00 * a->unk58.y * len / plat->unk2C->unk70;
                    func_80148C3C(&sp168, &sp148);
                    func_80148C3C(&sp158, &plat->act.unkAC);
                    func_801488C0(&sp148, &sp158, &sp168);
                    func_801489F0(&plat->act.unkAC, &sp148);
                }
            }
            if ((plat->unk14 & 0x10) && !(a->unk28 & 0x40000000)) {
                VSUB(&sp50, &a->unk58, &plat->act.unk58);
                if (a->unk28 & 1) {
                    sp50.y -= D_801ED680;
                }
                len = sqrtf((&sp50.x)[others[0]] * (&sp50.x)[others[0]] + (&sp50.x)[others[1]] * (&sp50.x)[others[1]]);
                if (len != 0.0f) {
                    (&sp50.x)[others[0]] /= len;
                    (&sp50.x)[others[1]] /= len;
                }
                dv = (&sp50.x)[others[0]] * (&p->unk00)[others[0]] + (&sp50.x)[others[1]] * (&p->unk00)[others[1]];
                if (dv < 0.0f) {
                    VSUB(&spD8, &proj, &plat->act.unk34);
                    if (plat->unk2C->unk3C != 0.0f) {
                        func_801490AC(&spD8, &spD8, -plat->unk2C->unk3C);
                    }
                    ang = sqrtf((&spD8.x)[others[0]] * (&spD8.x)[others[0]] +
                                (&spD8.x)[others[1]] * (&spD8.x)[others[1]]) * (-dv * len);
                    dv = (&sp50.x)[others[0]] * (&spD8.x)[others[1]] - (&sp50.x)[others[1]] * (&spD8.x)[others[0]];
                    if (ABS(dv) >= 0.25) {
                        ang *= dv;
                        plat->unk2C->unk20 = 0;
                        ang *= a->unkD0->unk00;
                        ang /= plat->unk2C->unk70 * 100000.0f;
                        if (axis == 1) {
                            plat->unk2C->unk50.y += ang;
                        } else {
                            (&plat->unk2C->unk50.x)[axis] -= ang;
                        }
                    }
                }
            }
        }
        if (plat->unk2C == NULL || (plat->unk14 & 0x10000)) {
            continue;
        }
        if (!(others[0] < 3 && others[1] < 3)) {
            if (res & 1) {
                break;
            }
            continue;
        }
        if ((&spE8.x)[axis] == 0.0f) {
            continue;
        }
        if (a->unkD8->unk184 == plat) {
            continue;
        }
        VSUB(&hit, &proj, &plat->act.unk34);
        (&hit.x)[axis] = 0.0f;
        len = sqrtf(hit.x * hit.x + hit.y * hit.y + hit.z * hit.z);
        ang = func_80147460((&hit.x)[others[1]], (&hit.x)[others[0]]);
        if (axis == 1) {
            ang += spE8.y;
        } else {
            ang -= (&spE8.x)[axis];
        }
        (&spD8.x)[others[0]] = (&hit.x)[others[0]] - len * cosf(ang);
        (&spD8.x)[others[1]] = (&hit.x)[others[1]] - len * sinf(ang);
        (&spD8.x)[axis] = 0.0f;
        func_80149568(&spD8);
        VSUB(&hit, &a->unk34, &proj);
        VADD(&hit, &hit, &D_801ED68C[i]);
        if ((&spE8.x)[axis] != 0.0f && (plat->unk14 & 0x10)) {
            for (k = 0; a->unkD8->unk000[k] != NULL; k++) {
                if (p != a->unkD8->unk000[k]) {
                    if (VDOT(&spD8, (Vec3f *)a->unkD8->unk000[k]) < -0.5) {
                        (&plat->unk2C->unk50.x)[axis] = -(&plat->unk2C->unk50.x)[axis] * a->unkD0->unk20;
                    }
                }
            }
        }
        if (axis == 1) {
            continue;
        }
        spD8.x *= len * ABS((&spE8.x)[axis]);
        spD8.y *= len * ABS((&spE8.x)[axis]);
        spD8.z *= len * ABS((&spE8.x)[axis]);
        VADD(&a->unk58, &a->unk58, &spD8);
        VSUB(&a->unk40, &a->unk40, &spD8);
        if (D_801ED8D8 != 0) {
            VADD(&sp118, &sp118, &spD8);
            VSUB(&D_8028F8B0, &D_8028F8B0, &refl[D_801ED8D8 - 1]);
            func_80148D0C(&spD8, &refl[D_801ED8D8 - 1], a->unk74);
            func_80149568(&spD8);
            VADD(&D_8028F8B0, &D_8028F8B0, &spD8);
        }
        a->unk74 = sqrtf(a->unk58.x * a->unk58.x + a->unk58.y * a->unk58.y + a->unk58.z * a->unk58.z);
    }
    if (bounced) {
        a->unk58 = sp118;
    }
    return res;
}
