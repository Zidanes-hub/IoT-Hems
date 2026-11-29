// =============================================================
//  HEMS-Casing.fs — Custom Feature Onshape (parametrik)
//  Casing Smart Plug HEMS — mengikuti geometri desain FIX
//  Cara pakai ada di chat / docs/onshape-build-steps.md §11
//  CATATAN: v1 — bila muncul error merah, kirim barisnya ke Cline
// =============================================================
FeatureScript 2030;
import(path : "onshape/std/geometry.fs", version : "2030.0");

// ---------- helper: persegi panjang pada bidang datar Z ----------
function rectOnZ(context is Context, id is Id, z is Length, cx is Length, cy is Length,
                 w is Length, h is Length)
{
    var sk = newSketchOnPlane(context, id, {
        "sketchPlane" : plane(vector(0, 0, z), vector(0, 0, 1), vector(1, 0, 0))
    });
    skRectangle(sk, "r", {
        "firstCorner" : vector(cx - w / 2, cy - h / 2),
        "secondCorner" : vector(cx + w / 2, cy + h / 2)
    });
    skSolve(sk);
    return sk;
}

// ---------- helper: lingkaran pada bidang datar Z ----------
function circOnZ(context is Context, id is Id, z is Length, cx is Length, cy is Length, r is Length)
{
    var sk = newSketchOnPlane(context, id, {
        "sketchPlane" : plane(vector(0, 0, z), vector(0, 0, 1), vector(1, 0, 0))
    });
    skCircle(sk, "c", { "center" : vector(cx, cy), "radius" : r });
    skSolve(sk);
    return sk;
}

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
        annotation { "Name" : "Posisi split dari belakang" }
        isLength(definition.zs, { (millimeter) : [5, 115] } as LengthBoundSpec);
    }
    {
        const w  = definition.w;
        const h  = definition.h;
        const d  = definition.d;
        const t  = definition.t;
        const zs = definition.zs;

        // ============ 1. BASE : pelat belakang (t) ============
        rectOnZ(context, id + "skBack", 0 * millimeter,
                0 * millimeter, 0 * millimeter, w, h);
        opExtrude(context, id + "exBack", {
                "entities" : qSketchRegion(id + "skBack", true),
                "direction" : vector(0, 0, 1),
                "endBound" : BoundingType.BLIND,
                "endDepth" : t
            });

        // ============ 2. BASE : dinding keliling (0 -> zs) ============
        var skBW = newSketchOnPlane(context, id + "skW", {
                "sketchPlane" : plane(vector(0, 0, 0), vector(0, 0, 1), vector(1, 0, 0))
            });
        skRectangle(skBW, "outer", {
                "firstCorner" : vector(-w / 2, -h / 2),
                "secondCorner" : vector(w / 2, h / 2)
            });
        skRectangle(skBW, "inner", {
                "firstCorner" : vector(-w / 2 + t, -h / 2 + t),
                "secondCorner" : vector(w / 2 - t, h / 2 - t)
            });
        skSolve(skBW);
        opExtrude(context, id + "exW", {
                "entities" : qSketchRegion(id + "skW", true),
                "direction" : vector(0, 0, 1),
                "endBound" : BoundingType.BLIND,
                "endDepth" : zs
            });

        // ============ 3. LID : dinding keliling (zs -> d-t) ============
        var skLW = newSketchOnPlane(context, id + "skLW", {
                "sketchPlane" : plane(vector(0, 0, zs), vector(0, 0, 1), vector(1, 0, 0))
            });
        skRectangle(skLW, "outer", {
                "firstCorner" : vector(-w / 2, -h / 2),
                "secondCorner" : vector(w / 2, h / 2)
            });
        skRectangle(skLW, "inner", {
                "firstCorner" : vector(-w / 2 + t, -h / 2 + t),
                "secondCorner" : vector(w / 2 - t, h / 2 - t)
            });
        skSolve(skLW);
        opExtrude(context, id + "exLW", {
                "entities" : qSketchRegion(id + "skLW", true),
                "direction" : vector(0, 0, 1),
                "endBound" : BoundingType.BLIND,
                "endDepth" : d - zs - t
            });

        // ============ 4. LID : panel depan (d-t -> d) ============
        rectOnZ(context, id + "skFront", d - t,
                0 * millimeter, 0 * millimeter, w, h);
        opExtrude(context, id + "exFront", {
                "entities" : qSketchRegion(id + "skFront", true),
                "direction" : vector(0, 0, 1),
                "endBound" : BoundingType.BLIND,
                "endDepth" : t
            });

        // ============ 5. BUKAAN di panel depan ============
        // 5a. soket 86.4 x 86.4 @ (X=+59.3 , Y=0)
        rectOnZ(context, id + "skSock", d - t - (1 * millimeter),
                59.3 * millimeter, 0 * millimeter, 86.4 * millimeter, 86.4 * millimeter);
        opExtrude(context, id + "exSock", {
                "entities" : qSketchRegion(id + "skSock", true),
                "direction" : vector(0, 0, 1),
                "endBound" : BoundingType.BLIND,
                "endDepth" : t + (2 * millimeter),
                "operationType" : NewBodyOperationType.NEW
            });
        opBoolean(context, id + "cutSock", {
                "tools" : qCreatedBy(id + "exSock", EntityType.BODY),
                "targets" : qCreatedBy(id + "exFront", EntityType.BODY),
                "operationType" : BooleanOperationType.SUBTRACTION
            });

        // 5b. jendela OLED 30.4 x 15.3 @ (X=-84.7 , Y=+28.6)
        rectOnZ(context, id + "skOled", d - t - (1 * millimeter),
                -84.7 * millimeter, 28.6 * millimeter, 30.4 * millimeter, 15.3 * millimeter);
        opExtrude(context, id + "exOled", {
                "entities" : qSketchRegion(id + "skOled", true),
                "direction" : vector(0, 0, 1),
                "endBound" : BoundingType.BLIND,
                "endDepth" : t + (2 * millimeter),
                "operationType" : NewBodyOperationType.NEW
            });
        opBoolean(context, id + "cutOled", {
                "tools" : qCreatedBy(id + "exOled", EntityType.BODY),
                "targets" : qCreatedBy(id + "exFront", EntityType.BODY),
                "operationType" : BooleanOperationType.SUBTRACTION
            });

        // 5c. tiga lubang LED Ø3.4 @ Y = 0
        for (var idx = 0; idx < 3; idx += 1)
        {
            var lx = (-95.4 + (idx * 10.7)) * millimeter;
            circOnZ(context, id + ("skLed" ~ idx), d - t - (1 * millimeter),
                    lx, 0 * millimeter, 1.7 * millimeter);
            opExtrude(context, id + ("exLed" ~ idx), {
                    "entities" : qSketchRegion(id + ("skLed" ~ idx), true),
                    "direction" : vector(0, 0, 1),
                    "endBound" : BoundingType.BLIND,
                    "endDepth" : t + (2 * millimeter),
                    "operationType" : NewBodyOperationType.NEW
                });
            opBoolean(context, id + ("cutLed" ~ idx), {
                    "tools" : qCreatedBy(id + ("exLed" ~ idx), EntityType.BODY),
                    "targets" : qCreatedBy(id + "exFront", EntityType.BODY),
                    "operationType" : BooleanOperationType.SUBTRACTION
                });
        }

        // ============ 6. SEKAT AC | LV di X = +12 (tebal 2.4) ============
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
                "endDepth" : 2.4 * millimeter
            });
    }, { "w" : 233 * millimeter, "h" : 108 * millimeter, "d" : 49.6 * millimeter,
         "t" : 2.4 * millimeter, "zs" : 25.6 * millimeter });


