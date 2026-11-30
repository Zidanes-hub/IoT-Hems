// =============================================================
//  HEMS-Casing.fs — v2 (30 Nov 2026)
//  Custom Feature Onshape: casing Smart Plug HEMS (geometri desain FIX)
//  Versi library DISESUAIKAN dengan akun Zidane: 3132 / common.fs
//
//  Perbaikan v1 -> v2:
//   1) BASE dan LID dipaksa jadi 2 part terpisah (NewBodyOperationType.NEW)
//   2) target boolean memakai bodi LID yang pasti ada (qCreatedBy exLW)
//   3) helper dirapikan; import common.fs (bukan geometry.fs)
//
//  Cara pakai: Feature Studio -> Ctrl+A, Delete, Ctrl+V -> Commit
//              Part Studio -> Add custom feature -> HEMS Casing -> Run
// =============================================================
FeatureScript 3132;
import(path : "onshape/std/geometry.fs", version : "3132.0");
// CATATAN: yang benar adalah geometry.fs (bukan common.fs).
// common.fs TIDAK mengekspor tipe dasar Length/Plane/Vector -> error
// "No declaration found for type Length".

// ---------------- helper ----------------
function skRectOnPlane(context is Context, id is Id, p is Plane,
                       cx is Length, cy is Length, w is Length, h is Length)
{
    var sk = newSketchOnPlane(context, id, { "sketchPlane" : p });
    skRectangle(sk, "r", {
            "firstCorner" : vector(cx - w / 2, cy - h / 2),
            "secondCorner" : vector(cx + w / 2, cy + h / 2)
        });
    skSolve(sk);
}

function skRingOnPlane(context is Context, id is Id, p is Plane,
                       w is Length, h is Length, t is Length)
{
    var sk = newSketchOnPlane(context, id, { "sketchPlane" : p });
    skRectangle(sk, "outer", {
            "firstCorner" : vector(-w / 2, -h / 2),
            "secondCorner" : vector(w / 2, h / 2)
        });
    skRectangle(sk, "inner", {
            "firstCorner" : vector(-w / 2 + t, -h / 2 + t),
            "secondCorner" : vector(w / 2 - t, h / 2 - t)
        });
    skSolve(sk);
}

function skCircleOnPlane(context is Context, id is Id, p is Plane,
                         cx is Length, cy is Length, r is Length)
{
    var sk = newSketchOnPlane(context, id, { "sketchPlane" : p });
    skCircle(sk, "c", { "center" : vector(cx, cy), "radius" : r });
    skSolve(sk);
}

// ---------------- custom feature ----------------
annotation { "Feature Type Name" : "HEMS Casing" }
export const hemsCasing = defineFeature(function(context is Context, id is Id, definition is map)
    precondition
    {
        annotation { "Name" : "Lebar X" }
        isLength(definition.w, { (millimeter) : [78, 400] } as LengthBoundSpec);
        annotation { "Name" : "Tinggi Y" }
        isLength(definition.h, { (millimeter) : [45, 200] } as LengthBoundSpec);
        annotation { "Name" : "Kedalaman Z" }
        isLength(definition.d, { (millimeter) : [25, 120] } as LengthBoundSpec);
        annotation { "Name" : "Tebal dinding" }
        isLength(definition.t, { (millimeter) : [1.2, 6] } as LengthBoundSpec);
        annotation { "Name" : "Posisi split (dari belakang)" }
        isLength(definition.zs, { (millimeter) : [5, 115] } as LengthBoundSpec);
    }
    {
        const w  = definition.w;
        const h  = definition.h;
        const d  = definition.d;
        const t  = definition.t;
        const zs = definition.zs;
        const up = vector(0, 0, 1);

        // ================= BASE (part 1): pelat belakang + dinding =================
        skRectOnPlane(context, id + "skBack", plane(vector(0, 0, 0), up, vector(1, 0, 0)),
                0 * millimeter, 0 * millimeter, w, h);
        opExtrude(context, id + "exBack", {
                "entities" : qSketchRegion(id + "skBack", true),
                "direction" : up,
                "endBound" : BoundingType.BLIND,
                "endDepth" : t,
                "operationType" : NewBodyOperationType.NEW
            });

        skRingOnPlane(context, id + "skBW", plane(vector(0, 0, 0), up, vector(1, 0, 0)), w, h, t);
        opExtrude(context, id + "exBW", {
                "entities" : qSketchRegion(id + "skBW", true),
                "direction" : up,
                "endBound" : BoundingType.BLIND,
                "endDepth" : zs
            });

        // ================= LID (part 2): dinding + panel depan =================
        skRingOnPlane(context, id + "skLW", plane(vector(0, 0, zs), up, vector(1, 0, 0)), w, h, t);
        opExtrude(context, id + "exLW", {
                "entities" : qSketchRegion(id + "skLW", true),
                "direction" : up,
                "endBound" : BoundingType.BLIND,
                "endDepth" : d - zs - t,
                "operationType" : NewBodyOperationType.NEW
            });

        skRectOnPlane(context, id + "skFront", plane(vector(0, 0, d - t), up, vector(1, 0, 0)),
                0 * millimeter, 0 * millimeter, w, h);
        opExtrude(context, id + "exFront", {
                "entities" : qSketchRegion(id + "skFront", true),
                "direction" : up,
                "endBound" : BoundingType.BLIND,
                "endDepth" : t
            });

        // ================= BUKAAN panel depan (semua di LID) =================
        const lidBody = qCreatedBy(id + "exLW", EntityType.BODY);
        const zCut = d - t - (1 * millimeter);
        const cutPlane = plane(vector(0, 0, zCut), up, vector(1, 0, 0));

        // --- soket 86.4 x 86.4, pusat X=+59.3 ---
        skRectOnPlane(context, id + "skSock", cutPlane,
                59.3 * millimeter, 0 * millimeter, 86.4 * millimeter, 86.4 * millimeter);
        opExtrude(context, id + "exSock", {
                "entities" : qSketchRegion(id + "skSock", true),
                "direction" : up,
                "endBound" : BoundingType.BLIND,
                "endDepth" : t + (2 * millimeter),
                "operationType" : NewBodyOperationType.NEW
            });
        opBoolean(context, id + "cutSock", {
                "tools" : qCreatedBy(id + "exSock", EntityType.BODY),
                "targets" : lidBody,
                "operationType" : BooleanOperationType.SUBTRACTION
            });

        // --- jendela OLED 30.4 x 15.3, pusat X=-84.7 Y=+28.6 ---
        skRectOnPlane(context, id + "skOled", cutPlane,
                -84.7 * millimeter, 28.6 * millimeter, 30.4 * millimeter, 15.3 * millimeter);
        opExtrude(context, id + "exOled", {
                "entities" : qSketchRegion(id + "skOled", true),
                "direction" : up,
                "endBound" : BoundingType.BLIND,
                "endDepth" : t + (2 * millimeter),
                "operationType" : NewBodyOperationType.NEW
            });
        opBoolean(context, id + "cutOled", {
                "tools" : qCreatedBy(id + "exOled", EntityType.BODY),
                "targets" : lidBody,
                "operationType" : BooleanOperationType.SUBTRACTION
            });

        // --- 3 lubang LED D3.4, Y=0, X = -95.4 / -84.7 / -73.9 ---
        for (var i = 0; i < 3; i += 1)
        {
            const cxLed = (-95.4 + i * 10.7) * millimeter;
            skCircleOnPlane(context, id + ("skLed" ~ i), cutPlane,
                    cxLed, 0 * millimeter, 1.7 * millimeter);
            opExtrude(context, id + ("exLed" ~ i), {
                    "entities" : qSketchRegion(id + ("skLed" ~ i), true),
                    "direction" : up,
                    "endBound" : BoundingType.BLIND,
                    "endDepth" : t + (2 * millimeter),
                    "operationType" : NewBodyOperationType.NEW
                });
            opBoolean(context, id + ("cutLed" ~ i), {
                    "tools" : qCreatedBy(id + ("exLed" ~ i), EntityType.BODY),
                    "targets" : lidBody,
                    "operationType" : BooleanOperationType.SUBTRACTION
                });
        }

        // ================= SEKAT AC | LV (part 3) di X=+12 =================
        var skS = newSketchOnPlane(context, id + "skSect", {
                "sketchPlane" : plane(vector(12 * millimeter, 0, 0),
                                      vector(1, 0, 0), vector(0, 1, 0))
            });
        skRectangle(skS, "s", {
                "firstCorner" : vector(-h / 2 + t, t),
                "secondCorner" : vector(h / 2 - t, d - (2 * t))
            });
        skSolve(skS);
        opExtrude(context, id + "exSect", {
                "entities" : qSketchRegion(id + "skSect", true),
                "direction" : vector(1, 0, 0),
                "endBound" : BoundingType.BLIND,
                "endDepth" : 2.4 * millimeter,
                "operationType" : NewBodyOperationType.NEW
            });
    }, {
        "w"  : 233 * millimeter,
        "h"  : 108 * millimeter,
        "d"  : 49.6 * millimeter,
        "t"  : 2.4 * millimeter,
        "zs" : 25.6 * millimeter
    });

