# First Tumbleton · Midjourney renders of 3D video game models

[View the valley, town and army camp](Midjourney.html) · [Review the selections and modeling notes](Midjourney-Review.md)

AGOT-strand · UE 5.9 · First Tumbleton · Nine-phase siege

Meg of Ashford is the only playable character without a selected full-body image. The latest jobs included two batches for Wat. Searches for “sandy” and “green shawl” found no match for Meg. Use her existing portrait for H07. For the next four views, attach the saved PNG on each card. [Open the interactive book](Midjourney.html) for direct image links and the suggested views.

## From image to model

1. Copy a base prompt into the Imagine bar. For a named hero, you can instead save the existing portrait from the book and use **From portrait** with the [Edit Model](https://docs.midjourney.com/hc/en-us/articles/48495453462797-Edit-Model). Each hero has a single portrait in the game’s [two portrait sheets](../../unreal/Strand/Art/Interface.md).
2. Choose one clear image. Attach that original again with **Edit with prompt** for each extra view. For people, start with the equipped view. Add side and back only for designs you like. Reserve face studies for close-ups. Save each image separately, for example `H01_base.png` or `H01_equipped.png`.
3. Check proportions, facial features, hands, repeated seams and strap paths across views. If they differ, keep the base as the design authority. For dragons, verify two hind legs and a pair of wing arms. These images guide sculpting and fitting. The game mesh, UVs, materials, rig, scale and collision still need separate work.

The prompts use [V9](https://docs.midjourney.com/hc/en-us/articles/32199405667853-Version), [Raw](https://docs.midjourney.com/hc/en-us/articles/32634113811853-Raw), [low stylization](https://docs.midjourney.com/hc/en-us/articles/32196176868109-Stylize) and a [frame shaped to the subject](https://docs.midjourney.com/hc/en-us/articles/31894244298125-Aspect-Ratio). The value 40 is a starting preference. Midjourney uses the V8.2 Edit Model for V9 edits.

## Scope

The [playable roster](../../unreal/Strand/Source/Strand/Core/StrandHeroes.cpp) supplies the names and roles. I followed the [selection portraits](../../unreal/Strand/Art/Interface.md) for likeness and colors where older assets differed. The [soldier armor](../../tools/battle/soldier_armour.py) and [dragons](../../tools/battlekit/dragons.py) guide silhouettes. Siege roles include suggested costumes for the [nine-phase scenario](First-Tumbleton-Implementation-Prompt.md). D03 and D04 are proposed original mounts. Reuse R09 on both winding wheels. Existing equipment and environments are optional refinements. Repeated houses, faces, crowd copies, materials and levels of detail can share references.

## Reusable character edits

**Clay render** · Attach the selected character image to inspect the sculpt without textures. The interactive book has a Clay prompt for every asset.

> Render the same 3D video game character model as a digital clay pass. Replace all textures with one matte light-grey material. Preserve the geometry, pose, camera and framing. Use raking light and subtle ambient occlusion to reveal armor thickness, layer separation and joint clearance. Plain charcoal background, clean silhouette, no wireframe or labels. --ar 2:3 --raw


**Side view**

> Render another view of the same textured 3D video game character model in Unreal Engine 5. Use a true left profile with minimal perspective. Preserve identity, body proportions, garment lengths, buckles, asymmetrical details and relaxed A-pose. Single image, entire subject in frame, same neutral light and grey background. --ar 2:3 --raw

**Rear view**

> Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Render another view of the same textured 3D video game character model in Unreal Engine 5. Move the camera directly behind the same subject for a straight rear view. Preserve identity, body proportions, garment lengths, buckles, asymmetrical details and relaxed A-pose. Single image, entire subject in frame, same neutral light and grey background. --ar 2:3 --raw

**Close head**

> Render a close-up of the same 3D video game character model in Unreal Engine 5, headgear removed. Preserve facial proportions, age, hairline and scars. Sculpted eyelids and lips, physically based skin shading, individual hair strands. Straight on, crown to collarbones, relaxed jaw, level eyes. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --raw

**Change the face only** · Attach the body first and the chosen head second.

> Render the first 3D video game character model with the second reference’s facial sculpt, age, hairline and complexion. Preserve the first model’s body, equipment, stance, camera and lighting. Match the skin shader across the neck seam and fit the jaw naturally above the collar. --ar 2:3 --raw

## Playable cast

### H01 · Jeyne Flowers ★

Footly sworn sword · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A young adult woman with a strong square chin, dark brown plaits pinned at the nape and a short healed cheek scar. A single oxblood scarf knot under the chin, dented bright steel shoulder plates over a blackened breastplate, riveted mail at elbows and hips, worn sword belt, articulated gauntlets and steel shins. Overlapping steel pauldrons with rolled edges, individually modeled mail rings at the joints and soft folds where the scarf tucks beneath the collar. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Put a straight longsword point down in her right hand and a heavy tapered black heater shield on her left forearm, turned outward. Show the shoulder clearance above the rim. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### H02 · Pate of Longtable

Merryweather spearman · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A sturdy middle-aged man with a windburned nose, heavy creases and a full brown beard going grey under a wide open kettle helm. Mail coif tucked into a faded oxblood coat of plates, three rows of dark rivets, one reinforced shoulder, cracked brown belt, black wool hose and muddy turnshoes. Raised rivets catch the light above the quilted coat. The beard rests over the curved mail collar with clear separation. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Put a long upright ash spear with a single white linen tie below the socket in his right hand and strap a small heater shield to his left arm. Include the entire spear. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 1:2 --raw

### H03 · Ellyn Rivers

Riverlands archer · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A lean adult woman with an auburn braid, freckles across a straight nose and a charcoal hood pushed down behind the neck. Close quilted black jack, oxblood piping, clear drawing shoulder, smooth leather bracer on the left forearm, right-hand shooting glove, grey goose fletchings in a slim back quiver, low boots. Sculpted hood folds, close-fitting draw sleeve and a separate quiver sitting clear of the shoulder blade. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show the yew longbow upright in her left hand beside her body. Her right hand reaches a single arrow over her right shoulder. Show the clear path of the string past the sleeve. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### H04 · Gaemon Waters

Ashwing’s rider · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A wiry young adult man with shoulder-length ash-blond hair tucked behind the ears and a narrow sunburned face. Small black leather scales over a high-neck riding jacket, short crimson cloak falling behind the shoulders, paired waist rings, reinforced inner thighs, long gloves and tall boots with flat inner seams. Individually layered leather scales, a separate short cloak and clear seat panel seams for mounted animation. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show him standing on the ground with the short cloak lifted gently away from the back, both hands holding separate dark leather rein loops at belt level. Make the harness attachment points visible. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### H05 · Alys of Oldtown ★

Hightower guard · Greens

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A powerful woman in her thirties, olive skin, intent brown eyes and raven hair bound in a tight low bun. Satin silver breastplate with a shallow central ridge, compact overlapping pauldrons, forest green split surcoat, dark bronze buckles, plated wrists, broad leather belt and fitted greaves. Beveled silver plate edges, separate shoulder lames and green cloth visible in the joint gaps. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Put a broad short sword point down in her right hand and a green round wooden shield on her left forearm. Tilt the shield away to expose the leather forearm strap and boss. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### H06 · Wat the Pike

Honeywine levy · Greens

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A stocky older bald man with deep forehead furrows, a blunt nose and close grey beard. Moss green gambeson with vertical quilting and a patched elbow, loose mail collar, broad waist strap, one worn steel shoulder, thick gloves, wool leg wraps and heavy ankle boots. Deep stitched quilting under the mail collar, a rounded belly and heavy leather folds around the wrists. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Put a short upright boar spear with small stop lugs in his right hand and a weathered round green shield on his left arm. Show the spear butt and head. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### H07 · Meg of Ashford

Reach bowyer · Greens

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A compact adult woman with a sandy blond braid wrapped close to the head, sharp green eyes and a broad cheek line. A short forest green shawl pinned behind the drawing shoulder, dark leather jack over thin quilting, left bracer with bone toggles, back quiver with barred fletchings, soft knee boots. Layered shawl folds behind the draw arm, separate bracer toggles and individual quiver feathers. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Put a compact yew bow upright in her left hand and a single arrow in her right hand. Keep both clear of the torso and reveal how the shawl clears the string. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### H08 · Aethan Flowers

Cindermaw’s rider · Greens

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A tall broad adult man with sea-tanned skin, dark curls and a short beard. Dark embossed bronze scales on a green leather riding coat, a heavy anchor-link chain secured across the chest, split riding skirts, reinforced knees, broad gauntlet cuffs and high boots. Raised bronze scales, individually modeled chain links and a riding coat split cleanly at the hips. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show him on foot looking calmly forward, one leather rein loop in each hand. Expose the anchor chain fastening, the saddle belt rings and the leg panels. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

## Soldier types

### S01 · Footly shield infantry

Sword and heater shield · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A broad adult foot soldier in an open pointed bascinet with padded liner, dark steel breastplate, stepped shoulder lames, mail skirt, charcoal split tunic with a narrow red hem, two hanging thigh plates, practical leather shoes. A single pale caltrop badge at the breast. Separate breastplate and thigh guards with rounded edges and visible suspension straps. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Put a plain arming sword low in the right hand and a tapered heater shield with a worn pale caltrop on the left arm. Angle the shield outward so the feet remain visible. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### S02 · Longtable spear line ★

Long spear and heater shield · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A tall lean adult levy soldier under a shallow black kettle hat, mail neck curtain, soot-grey wool coat of plates with triangular rivet groups, faded oxblood shoulder strip, lighter left pauldron, narrow belt, doubled knee patches and laced boots. Distinct helmet brim, hanging mail and raised plate rivets. Cloth bunches naturally at the belt. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show a long upright pale ash spear and a small strapped heater shield in a braced stance. Show the distance between the forward foot and spear butt. Keep the entire spear in frame. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 1:2 --raw

### S03 · Riverlands bow line

Longbow and quiver · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A rangy adult archer with a low padded cap, quilted charcoal jack, faded wine sleeves, slim shoulder guards, bare draw fingertips, long leather left bracer, angled back quiver with white flights and soft mud-stained boots. The left sleeve has one ochre repair. Close-fitting sleeve geometry with a smooth string-facing bracer, separate quiver and visible strap route. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show a tall unpainted longbow in the left hand, held to the side with the string relaxed and the right hand near the exposed nocks. Show bow tip to tip. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### S04 · Oldtown shield infantry

Broad blade and round shield · Greens

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A compact adult city soldier in a rolled-brim steel kettle helmet with cheek straps, silvered breastplate over mail, deep green tabard, bronze shoulder rivets, small hanging thigh plates and heavy shoes. A simplified pale beacon tower badge on the breast. Separate cheek straps, beveled plate edges and a distinct cloth layer beneath the thigh plates. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show a broad blade held down in the right hand and a round green plank shield bearing a pale tower on the left. Show the metal rim, boss and clear elbow bend. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### S05 · Honeywine spear line

Boar spear and round shield · Greens

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A stout adult field soldier in an open sallet with a short tail, mail aventail, moss quilted coat with dark rows of paired rivets, asymmetric shoulder plates, old bronze belt hook, thick wool leggings and scuffed hobnailed boots. Overlapping neck plates, modeled belt hardware and elbow folds compressed beneath the guards. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show a winged boar spear standing upright at the right side and a small green round shield strapped to the left forearm. Include the short lugs beneath the blade. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### S06 · Reach wall archer ★

Yew bow and quiver · Greens

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A slim adult garrison archer in a banded iron spangenhelm with an open face, forest green padded jack, narrow brown shoulder straps, supple elbow caps, fitted left bracer, back quiver with grey feathers and low dark shoes. A pale cuff marks the bow arm. Raised helmet bands, quilted channels and a separate back quiver with individual arrow shafts. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Add a compact yew bow in the left hand, its upper limb clear of the helmet. Rest the right hand on the arrow nocks, with the shoulder strap visible. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

## Face studies

### F01 · Shield veteran

Bone structure

Unreal Engine 5 close-up of a realistic 3D video game head model for a medieval RPG. An adult man around fifty with a broad jaw, one healed bend in the nose, close silver curls, heavy upper lids, uneven salt-and-pepper stubble and a crease on one side of the mouth. High-resolution digital sculpt, defined orbital rims, modeled tear ducts, fine pore normals, subtle subsurface scattering and groomed hair. Front view, crown to collarbones, plain linen collar, relaxed facial rig, closed lips, ears exposed. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Three-quarter edit**

> Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Turn the same head 35 degrees to reveal cheek projection and the far eye. Preserve the same face, hairline, age, jaw shape, ear placement and neutral expression. Single image, crown to collarbones in frame, same neutral light and grey background. --ar 4:5 --raw

### F02 · Young bow hand

Soft tissue

Unreal Engine 5 close-up of a realistic 3D video game head model for a medieval RPG. A young adult woman in her twenties with deep brown skin, a rounded jaw, widely spaced dark eyes, full lower lip, short tight coils swept back and a faint indentation at the chin. High-resolution digital sculpt, defined orbital rims, modeled tear ducts, fine pore normals, subtle subsurface scattering and groomed hair. Front view, crown to collarbones, plain linen collar, relaxed facial rig, closed lips, ears exposed. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Three-quarter edit**

> Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Turn the same head 35 degrees to reveal cheek projection and the far eye. Preserve the same face, hairline, age, jaw shape, ear placement and neutral expression. Single image, crown to collarbones in frame, same neutral light and grey background. --ar 4:5 --raw

### F03 · Seasoned spear hand

Age and beard

Unreal Engine 5 close-up of a realistic 3D video game head model for a medieval RPG. A lean older adult man with tawny skin, high cheekbones, hollow temples, a long narrow nose, thinning hair brushed back and a short wedge of iron-grey beard with sparse cheeks. High-resolution digital sculpt, defined orbital rims, modeled tear ducts, fine pore normals, subtle subsurface scattering and groomed hair. Front view, crown to collarbones, plain linen collar, relaxed facial rig, closed lips, ears exposed. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Three-quarter edit**

> Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Turn the same head 35 degrees to reveal cheek projection and the far eye. Preserve the same face, hairline, age, jaw shape, ear placement and neutral expression. Single image, crown to collarbones in frame, same neutral light and grey background. --ar 4:5 --raw

### F04 · Wall guard

Brow and hairline

Unreal Engine 5 close-up of a realistic 3D video game head model for a medieval RPG. A sturdy adult woman in her forties with olive skin, blunt cheekbones, a strong arched brow, one slightly hooded eyelid, dark hair greying at the temples tied low and a tiny old notch in one eyebrow. High-resolution digital sculpt, defined orbital rims, modeled tear ducts, fine pore normals, subtle subsurface scattering and groomed hair. Front view, crown to collarbones, plain linen collar, relaxed facial rig, closed lips, ears exposed. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Three-quarter edit**

> Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Turn the same head 35 degrees to reveal cheek projection and the far eye. Preserve the same face, hairline, age, jaw shape, ear placement and neutral expression. Single image, crown to collarbones in frame, same neutral light and grey background. --ar 4:5 --raw

### F05 · New recruit

Clean-shaven jaw

Unreal Engine 5 close-up of a realistic 3D video game head model for a medieval RPG. A clean-shaven adult man in his twenties with warm beige skin, a broad midface, straight dark brows, low nose bridge, prominent ears and thick straight black hair cropped close at the sides. High-resolution digital sculpt, defined orbital rims, modeled tear ducts, fine pore normals, subtle subsurface scattering and groomed hair. Front view, crown to collarbones, plain linen collar, relaxed facial rig, closed lips, ears exposed. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Three-quarter edit**

> Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Turn the same head 35 degrees to reveal cheek projection and the far eye. Preserve the same face, hairline, age, jaw shape, ear placement and neutral expression. Single image, crown to collarbones in frame, same neutral light and grey background. --ar 4:5 --raw

### F06 · Town elder

Age and expression

Unreal Engine 5 close-up of a realistic 3D video game head model for a medieval RPG. An older woman in her sixties with weathered light brown skin, fine silver hair drawn back, a narrow chin, pronounced smile lines at rest, folded upper lids and a long straight nose. High-resolution digital sculpt, defined orbital rims, modeled tear ducts, fine pore normals, subtle subsurface scattering and groomed hair. Front view, crown to collarbones, plain linen collar, relaxed facial rig, closed lips, ears exposed. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Three-quarter edit**

> Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Render another view of the same textured 3D video game head model in Unreal Engine 5. Turn the same head 35 degrees to reveal cheek projection and the far eye. Preserve the same face, hairline, age, jaw shape, ear placement and neutral expression. Single image, crown to collarbones in frame, same neutral light and grey background. --ar 4:5 --raw

## Siege roles

### R01 · Winter Wolf veteran ★

Wall assault · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A thickset man in his late fifties with a flattened nose, grey beard tied short, plain iron nasal helm, grey sheepskin over one shoulder, battered mail shirt, charcoal wool skirt, oxblood wrist tie, iron splints over the shins. Fur rubbed bare where a shield strap crosses it. Clumped fur groom over linked mail, raised shin splints and full thickness at the hide edge. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Add a short iron axe and a battered round plank shield carried low. Keep the fur, strap path and free elbow visible. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### R02 · Ladder carrier

Assault detail · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A wiry adult climber in a close black skullcap, cropped quilted jack, short mail sleeves, red upper-arm band, stitched leather palms, rope belt, empty angled scabbard frog, close leggings and flexible rawhide soles. A padded patch caps the right shoulder. Separate equipment meshes, visible edge thickness and clearance for bending elbows and knees. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show this climber on three wooden ladder rungs in side view. Sword secured at the hip, both hands gripping different rungs, one knee raised, toe and heel clear of the rails. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### R03 · Riverlands ram bearer

Postern attack · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A heavy adult porter with a short black beard, close iron cap, patched charcoal gambeson with thick wool shoulder bolster, oxblood sash tucked flat, forearms wrapped in linen, broad leather mitts, short skirt and reinforced boots. Separate equipment meshes, visible edge thickness and clearance for bending elbows and knees. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show him in side view gripping the hanging rope handle of a horizontal oak ram with both hands, knees bent, the handle and his feet visible. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 3:2 --raw

### R04 · Mounted reserve

Heavy cavalry · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A tall adult cavalry soldier wearing a swept black sallet with visor raised, red padded neck roll, dark fluted breastplate, divided skirt over mail, reinforced inner knees and steel sabatons with short brass spurs. A lance rest projects from the right breast. Separate equipment meshes, visible edge thickness and clearance for bending elbows and knees. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show the rider in profile astride a bay warhorse in black and oxblood tack, lance upright, left hand on reins, both stirrup leathers and the seat position legible. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 3:2 --raw

### R05 · Footly standard bearer

Reserve signal · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. An adult veteran with a close-cropped beard, blackened sallet, flat red cross belt, iron shoulder plates, mail sleeves, heavy stitched socket on a waist belt and wide-soled boots. An ivory caltrop embroidered on the left shoulder. Separate equipment meshes, visible edge thickness and clearance for bending elbows and knees. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Place a black standard with a single ivory caltrop and oxblood border upright in the waist socket. Show hand spacing and the lower ferrule. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 1:2 --raw

### R06 · Field trumpeter

Charge signal · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A slight adult messenger with short dark curls under a soft coif, oxblood collar, dark sleeveless brigandine, narrow cross-body baldric, small leather case at the back and well worn running shoes. Separate equipment meshes, visible edge thickness and clearance for bending elbows and knees. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Add a curved ox horn on a narrow baldric raised to the mouth. Keep the fingers, mouthpiece and open end visible. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### R07 · Gate captain

Garrison command · Greens

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A middle-aged woman with a long face and greying hair under a lifted silver sallet. Narrow tower-shaped bronze clasp on a short green mantle, fitted steel cuirass, triple shoulder lames, mail voiders, key ring at the hip and articulated boots. Separate equipment meshes, visible edge thickness and clearance for bending elbows and knees. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show her pointing toward the stairs, a short sword down at her other side, mantle clear of the elbow and keys visible at the waist. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### R08 · Scorpion captain ★

Aim and release · Greens

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A lean middle-aged man with a close beard, narrow steel brow guard, green archer’s jack, leather throat flap and one bronze shoulder tab. Fitted sleeves, reinforced palms, close tool belt, thick flat-soled shoes. A wax tally tablet sits in a fitted belt case. Separate leather throat guard, beveled bronze tab and fitted tool case with a working flap seam. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show him in profile leaning into the timber tiller of a large deck-mounted crossbow, one hand guiding and one by the release, clear view of the hands. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 3:2 --raw

### R09 · Scorpion winder

Shared left and right crew · Greens

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A broad adult wall crewman in a padded moss cap, green archer’s jack with sleeves laced close, dark split work apron, brown leather palm guards, plain cinch belt and heavy treaded boots. Wear is concentrated at wrists and waist. Separate equipment meshes, visible edge thickness and clearance for bending elbows and knees. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show both hands alternating on one vertical wooden handwheel, relaxed knees, elbows clear of the spokes. Show full figure and wheel in profile. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 3:2 --raw

### R10 · Scorpion loader

Bolt carrier · Greens

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A long-limbed adult crewman in a low iron cap, green quilted archer’s coat, stitched shoulder pad, leather wrist guards, narrow bronze belt and ankle boots. A reinforced grey leather strip runs down the padded shoulder. Separate equipment meshes, visible edge thickness and clearance for bending elbows and knees. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Add a single long heavy finned bolt carried upright at the padded shoulder. Show both gripping hands and the entire bolt. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### R11 · Parapet defender

Stones and vessels · Greens

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A weathered adult wall guard in a short kettle helm, dark green wool coat, plain steel collar, long leather apron with a split front, elbow-length mitts and thick ankle boots. Soot on the turned cuffs. Separate equipment meshes, visible edge thickness and clearance for bending elbows and knees. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show both mittened hands on opposite handles of a squat iron pouring vessel at waist height. Emphasize the planted stance and wrist clearance. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### R12 · Market smith

Town civilian · Independent

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. An adult woman with strong forearms, dark hair under a plain flax kerchief, rolled linen sleeves, soot-darkened leather apron over a faded clay wool dress, broad work shoes and a single iron buckle. A rectangular repair marks the apron. Sculpted garment folds, thick hems and separate belt accessories. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show her holding a small smith’s hammer low at her side and lifting the apron hem to step over a timber. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### R13 · Market trader

Evacuation · Independent

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A stooped older man with deep brown skin, white temple hair, river-blue hood folded down, faded ochre tunic, soft wool hose, patched ankle shoes, worn coin purse, kerchief at the throat and a narrow diagonal carrying strap. Sculpted garment folds, thick hems and separate belt accessories. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Add a small tied linen bundle slung across his back, one hand holding its strap. Show the weight shift and clear outline of the bundle. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### R14 · Field attendant

Wounded evacuation · Independent

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. An adult healer in an undyed linen head wrap and a dusty blue wool overgown hitched above the boots, sleeves tied back, broad soft satchel of rolled linen, split apron, flat shoes and a small pewter clasp. Sculpted garment folds, thick hems and separate belt accessories. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show a clean linen bandage drawn between the hands with the open satchel visible, natural hand tension and clear view of the fingers. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### R15 · Rear-guard rider

Betrayal concept · Blacks

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. An older wiry adult rider with thinning dark hair, a long lined face, soot-black riding leathers, worn oxblood shoulder cape with a pale stitched edge, dull nickel rings and a split padded seat. A pale diagonal seam runs from right shoulder to left hip. Separate equipment meshes, visible edge thickness and clearance for bending elbows and knees. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show the rider holding a pair of dark leather rein loops at the hips. Reveal the diagonal seam, harness closures and glove grip. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

### R16 · Relief rider

Optional aerial reinforcement · Independent

Unreal Engine 5 character viewer, one fully textured 3D video game character model for a realistic medieval RPG. A lean adult woman with a cropped dark braid, umber riding jack with overlapping rawhide ribs, muted blue neck binding, slim brass harness clasps, split skirts, reinforced seat and high boots. A pale blue forked panel hangs behind the left shoulder. Separate equipment meshes, visible edge thickness and clearance for bending elbows and knees. Sculpted anatomy, PBR materials with distinct surface roughness. Full-body front view in a neutral rigging A-pose, arms angled away from the torso, empty hands, feet apart, head and boots fully visible. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery

**Equipped edit**

> Pose the same textured 3D video game character model in the Unreal Engine 5 character viewer. Show her gripping paired reins off the saddle, one elbow bent and the other extended, with the back panel and knee seams visible. Preserve the face, costume meshes and PBR materials. Show natural grip and contact shadows, all equipment and both feet in frame. --ar 2:3 --raw

## Mounts

### D01 · Ashwing

Existing mount

Unreal Engine 5 creature viewer, fully textured 3D video game dragon model for a realistic medieval RPG. Swift long-necked wyvern, lean tapered rib cage, pewter grey overlapping scales fading to warm ivory along the throat, amber eyes, split crown of backward horns and thin trailing vanes, umber wing membranes, long tapering tail. One anatomically plausible grounded dragon, exactly two hind legs and two wings serving as forelimbs, folded wings supported on knuckles. Full left profile, snout to tail tip in frame. Sculpted flight muscles, layered scale relief, keratin horns and thin translucent PBR wing membranes stretched between articulated wing fingers. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, rider, saddle, flames, smoke

**Wings edit**

> Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Show this same wyvern from directly overhead, wings spread symmetrically in a flat glide, tail straight, two hind legs, forelimbs entirely formed by the wings. Preserve horn shape, color boundaries and markings. Both wingtips and entire tail within frame against grey. --ar 2:1 --raw

### D02 · Cindermaw

Existing mount

Unreal Engine 5 creature viewer, fully textured 3D video game dragon model for a realistic medieval RPG. Heavy wyvern, deep blunt jaw, low swept horn crown, short thick neck, charcoal dorsal plates over rust brown flanks, copper wing fingers and burnt orange membranes, powerful haunches, stout tapering tail. One anatomically plausible grounded dragon, exactly two hind legs and two wings serving as forelimbs, folded wings supported on knuckles. Full left profile, snout to tail tip in frame. Sculpted flight muscles, layered scale relief, keratin horns and thin translucent PBR wing membranes stretched between articulated wing fingers. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, rider, saddle, flames, smoke

**Wings edit**

> Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Show this same wyvern from directly overhead, wings spread symmetrically in a flat glide, tail straight, two hind legs, forelimbs entirely formed by the wings. Preserve horn shape, color boundaries and markings. Both wingtips and entire tail within frame against grey. --ar 2:1 --raw

### D03 · Rear-guard dragon

Proposed rogue

Unreal Engine 5 creature viewer, fully textured 3D video game dragon model for a realistic medieval RPG. Massive mature wyvern with a wedge-shaped skull, paired lateral ivory horns, soot-black skin, a conspicuous chalk-white band across the wing elbows, old healed crescent notch in the left membrane and a long smooth tail. One anatomically plausible grounded dragon, exactly two hind legs and two wings serving as forelimbs, folded wings supported on knuckles. Full left profile, snout to tail tip in frame. Sculpted flight muscles, layered scale relief, keratin horns and thin translucent PBR wing membranes stretched between articulated wing fingers. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, rider, saddle, flames, smoke

**Wings edit**

> Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Show this same wyvern from directly overhead, wings spread symmetrically in a flat glide, tail straight, two hind legs, forelimbs entirely formed by the wings. Preserve horn shape, color boundaries and markings. Both wingtips and entire tail within frame against grey. --ar 2:1 --raw

### D04 · Relief dragon

Proposed second interceptor

Unreal Engine 5 creature viewer, fully textured 3D video game dragon model for a realistic medieval RPG. Slender wyvern with a narrow beak-like snout, dark blue slate scales over a pale tawny underside, low forked crest, tapered wings with pale outer margins and a rudder-like tail tip. One anatomically plausible grounded dragon, exactly two hind legs and two wings serving as forelimbs, folded wings supported on knuckles. Full left profile, snout to tail tip in frame. Sculpted flight muscles, layered scale relief, keratin horns and thin translucent PBR wing membranes stretched between articulated wing fingers. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, rider, saddle, flames, smoke

**Wings edit**

> Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Pose the same rigged 3D video game dragon model in Unreal Engine 5, keeping the sculpt and PBR materials. Show this same wyvern from directly overhead, wings spread symmetrically in a flat glide, tail straight, two hind legs, forelimbs entirely formed by the wings. Preserve horn shape, color boundaries and markings. Both wingtips and entire tail within frame against grey. --ar 2:1 --raw

### D05 · Reserve warhorse

Cavalry base

Unreal Engine 5 creature viewer, fully textured 3D video game warhorse model for a realistic medieval RPG. Stocky bay warhorse with a deep barrel, muscular shoulders, short dark mane, one white left hind sock, black tail and a small off-centre star on the forehead. Bare back, calm stance, all four hooves separately visible. One animal, complete side profile from muzzle to tail. Sculpted equine musculature under a short PBR coat, strand groom on mane and tail, defined tendons and separate hoof material. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, rider, saddle, flames, smoke

**Tack edit**

> Pose the same rigged 3D video game warhorse model in Unreal Engine 5, keeping the sculpt and PBR materials. Fit a high wooden war saddle over a charcoal pad edged in oxblood, chestnut bridle and a pair of steel stirrups. Keep the same horse and profile with all four hooves visible, riderless. --ar 3:2 --raw

## Equipment

### K01 · Longsword

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game weapon model for a realistic medieval RPG. Straight double-edged longsword upright, broad shallow fuller, simple downswept quillons, black leather grip with a worn oxblood collar, wheel pommel, bright rubbed edges, tip and pommel visible. Crisp bevels, clearly modeled joins, directional tool marks and contrasting PBR roughness on grip and striking surfaces. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K02 · Heater shield

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game shield model for a realistic medieval RPG. Slightly convex tapered heater shield of joined planks, charcoal linen face, one large ivory caltrop, narrow oxblood edging, worn stitched rawhide binding, small bronze rivets. Visible rim thickness, individually modeled studs and worn paint revealing the plank grain beneath. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

**Back edit**

> Render another view of the same textured 3D video game shield model in Unreal Engine 5. Show the inside of the same shield, square to the camera. Retain outline, edge wear and rivet positions. Reveal plank joints, a leather handgrip, a wider forearm strap, adjustment holes and padding, all unobstructed. --ar 4:5 --raw

### K03 · Broad sword

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game weapon model for a realistic medieval RPG. Broad single-handed double-edged sword upright, short central fuller, silvered straight guard with squared ends, green-black hide grip and flat bronze disc pommel, complete outline. Crisp bevels, clearly modeled joins, directional tool marks and contrasting PBR roughness on grip and striking surfaces. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K04 · Round shield

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game shield model for a realistic medieval RPG. Round plank shield faced in worn forest green paint, pale beacon tower, shallow iron boss, even brass stud spacing and dark hide-bound rim, slight dish visible. Visible rim thickness, individually modeled studs and worn paint revealing the plank grain beneath. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

**Back edit**

> Render another view of the same textured 3D video game shield model in Unreal Engine 5. Show the inside of the same shield, square to the camera. Retain outline, edge wear and rivet positions. Reveal plank joints, a leather handgrip, a wider forearm strap, adjustment holes and padding, all unobstructed. --ar 1:1 --raw

### K05 · Ash spear

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game weapon model for a realistic medieval RPG. Long straight pale ash spear resting horizontally, narrow leaf head, long dark socket, white linen tie, thumb-polished shaft, small iron butt cap, both ends in frame. Crisp bevels, clearly modeled joins, directional tool marks and contrasting PBR roughness on grip and striking surfaces. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K06 · Boar spear

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game weapon model for a realistic medieval RPG. Short heavy boar spear resting horizontally, dark straight shaft, broad central blade with paired short stopping lugs, leather hand wrap, iron heel, entire profile visible. Crisp bevels, clearly modeled joins, directional tool marks and contrasting PBR roughness on grip and striking surfaces. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K07 · River longbow

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Tall upright self bow of pale yew sapwood and dark heartwood, narrow horn tips, a slim linen string and one worn brown grip, symmetrical gentle bend, both tips visible. Sculpted limb taper, separate taut string geometry, wrapped grip and subtle PBR highlights along the wood grain. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K08 · Wall bow

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Compact upright yew bow, thick oval belly, dark horn nocks, green serving at the handle, single taut flax string, both tips visible. Sculpted limb taper, separate taut string geometry, wrapped grip and subtle PBR highlights along the wood grain. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K09 · Back quiver

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Tapered leather back quiver with a reinforced oval throat, dark shoulder strap, worn brass rings and staggered grey goose fletchings, attachment buckles visible. Layered leather geometry, inset stitching, independent metal fittings and polished PBR highlights at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K10 · Bow arrow

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game weapon model for a realistic medieval RPG. One complete arrow horizontal, pale straight shaft, triangular iron point, three neatly bound goose feather flights and a horn reinforced nock. Crisp bevels, clearly modeled joins, directional tool marks and contrasting PBR roughness on grip and striking surfaces. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K11 · Glove and vambrace

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game armor model for a realistic medieval RPG. Single right articulated steel gauntlet joined to a tapered forearm guard, relaxed half-open fingers, separate knuckle lames, worn glove beneath, inner wrist straps visible through the opening. Separate fitted pieces with visible inner surfaces, edge thickness, believable fasteners and fine PBR surface wear. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K12 · Archer’s bracer

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game armor model for a realistic medieval RPG. Single left forearm guard, curved saddle-brown leather, smooth inner bowstring surface, two slim outer straps and bone toggles, worn rolled edges. Separate fitted pieces with visible inner surfaces, edge thickness, believable fasteners and fine PBR surface wear. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K13 · Bascinet

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game armor model for a realistic medieval RPG. Open pointed blackened bascinet with a swept nape, rolled steel opening, brass pins, visible quilted liner, cheek straps and three overlapping neck plates. Separate fitted pieces with visible inner surfaces, edge thickness, believable fasteners and fine PBR surface wear. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K14 · Kettle helmet

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game armor model for a realistic medieval RPG. Low iron kettle helmet with a flared rolled brim, hammered ribs, worn cheek straps and the rim of a quilted linen liner. Separate fitted pieces with visible inner surfaces, edge thickness, believable fasteners and fine PBR surface wear. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K15 · Sallet

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game armor model for a realistic medieval RPG. Open silvered sallet with a long swept tail, two nape plates, lifted visor and bronze side pivots, dark arming cap visible inside. Separate fitted pieces with visible inner surfaces, edge thickness, believable fasteners and fine PBR surface wear. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K16 · Banded helmet

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game armor model for a realistic medieval RPG. Open spangenhelm of four smoke-dark iron panels joined by narrow raised bands with round rivets, leather chin strap, padded rim. Separate fitted pieces with visible inner surfaces, edge thickness, believable fasteners and fine PBR surface wear. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K17 · Northman’s axe

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game weapon model for a realistic medieval RPG. Compact bearded iron hand axe, broad rubbed cutting bevel, visible haft eye, slightly curved ash handle, oxblood leather heel wrap. Crisp bevels, clearly modeled joins, directional tool marks and contrasting PBR roughness on grip and striking surfaces. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K18 · Gate maul

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game weapon model for a realistic medieval RPG. Iron-banded hardwood maul with blunt squared head, pitted end grain, thick worn haft and dark leather wrap. Crisp bevels, clearly modeled joins, directional tool marks and contrasting PBR roughness on grip and striking surfaces. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K19 · Footly standard

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Upright ash standard bearing a single hanging charcoal banner edged in oxblood with an ivory caltrop, worn lower hem and plain iron ferrule, slack cloth. Sculpted cloth folds, rolled seams, woven fabric normal detail and subtle fuzz along edges. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K20 · Oldtown standard

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Upright standard bearing a single forest green hanging banner with one pale beacon tower and a gold diamond above, bronze finial, slack cloth. Sculpted cloth folds, rolled seams, woven fabric normal detail and subtle fuzz along edges. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K21 · Signal horn

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Curved pale ox horn, polished dark tip, narrow bronze mouthpiece, two simple bronze bands and folded leather baldric. Layered leather geometry, inset stitching, independent metal fittings and polished PBR highlights at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K22 · Dragon saddle

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Deep single seat dragon saddle with high rear cantle, dark oxhide over an arched wooden tree, thick padded underside spanning a dorsal ridge, paired safety rings and broad girth anchors. Layered leather geometry, inset stitching, independent metal fittings and polished PBR highlights at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K23 · Neck band and reins

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Broad leather dragon neck collar with raised reinforced ring tabs, paired brass rings, two separate dark rein loops and stitched keepers, laid flat in an open oval. Layered leather geometry, inset stitching, independent metal fittings and polished PBR highlights at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K24 · Horse tack

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. High wooden war saddle in worn chestnut leather on a charcoal pad edged oxblood, arched pommel, steel stirrups and broad girth, balanced hanging leathers. Layered leather geometry, inset stitching, independent metal fittings and polished PBR highlights at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K25 · Cavalry lance

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game weapon model for a realistic medieval RPG. Single horizontal tapered ash lance with small steel point, plain flared handguard, dark grip, short oxblood pennon resting flat, complete shaft visible. Crisp bevels, clearly modeled joins, directional tool marks and contrasting PBR roughness on grip and striking surfaces. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K26 · Quilted cap

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Low close fitting arming cap, buff linen channels, dark sweat band, short ear flaps and two narrow ties, stitching around the crown visible. Sculpted cloth folds, rolled seams, woven fabric normal detail and subtle fuzz along edges. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### K27 · Wound dressing

Equipment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Single tightly rolled strip of unbleached linen partly unfurled, frayed selvedge and a simple woven tie, soft folds along the loose end. Sculpted cloth folds, rolled seams, woven fabric normal detail and subtle fuzz along edges. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

## Siege works

### P01 · Scaling ladder

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Single upright tall narrow oak scaling ladder, parallel hand-hewn rails, evenly spaced inset ash rungs, rope bindings at the ends and muddy iron feet, complete outline. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P02 · Main gatehouse

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Fortified prosperous river town gatehouse, twin round pale limestone towers, squat slate caps, broad unobstructed stone arch, vaulted passage open through to daylight and timber fighting gallery. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P03 · Gate leaf

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Single massive arched half-door, flat meeting edge on the right, vertical oak planks with iron strap hinges on the left, inner diagonal brace, open beam socket, viewed from the yard. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

**Damaged edit**

> Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Show a cooled, partly burned version of this same object at the same angle. Keep its footprint, fixings and identity. Show charred wood, a break exposing grain, bent fittings and open gaps. Plain grey studio background, clear air. --ar 2:3 --raw

### P04 · Locking beam

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. One heavy horizontal squared oak gate bar, blunt worn ends, paired iron lifting loops, burnished wear patches at the sockets and a single narrow central iron band. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P05 · Curtain wall

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Straight modular limestone wall section, thick crenellated parapet, broad stone walk, regular flush ends, corbelled inner ledge, moss at the foot and pale chipped coping. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P06 · Gate stair

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Straight outdoor flight of worn limestone stairs against a low masonry cheek, square landing at the top and simple timber handrail along the exposed edge, readable tread depth. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P07 · Fighting platform

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Timber wall-top fighting deck, heavy corbel braces, broad planked floor, waist-high plank screens separated by firing gaps and a clear rear edge. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P08 · Street barricade

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Low portable barricade made from two oak trestles, uneven planks and rope lashings, visible triangular feet, one loose lifting rail at waist height. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

**Damaged edit**

> Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Show a cooled, partly burned version of this same object at the same angle. Keep its footprint, fixings and identity. Show charred wood, a break exposing grain, bent fittings and open gaps. Plain grey studio background, clear air. --ar 2:1 --raw

### P09 · Concealed trench

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Single cutaway terrain section of shallow medieval battlefield trench, patched cover of turf over brushwood and woven hurdles, rough soil edges, dry straw showing underneath. Layered relief with irregular fractured edges, distinct silhouettes and natural PBR roughness variation. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P10 · Postern

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Little used narrow stone postern arch, recessed single iron-bound oak door, moss on limestone threshold, worn hinge stones, one small shutter hatch. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P11 · Unfinished wall

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Half-built corner of fieldstone rampart, abruptly stepped courses, exposed rubble core and rough timber scaffold, ladder-width access bay. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P12 · Hand ram

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Single horizontal stripped oak battering ram, battered iron nose cap, rope carrying loops in paired stations, cracked butt and dark knots, entire log visible. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

**Damaged edit**

> Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Show a cooled, partly burned version of this same object at the same angle. Keep its footprint, fixings and identity. Show charred wood, a break exposing grain, bent fittings and open gaps. Plain grey studio background, clear air. --ar 3:1 --raw

### P13 · Castle scorpion

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Heavy deck-mounted medieval giant crossbow, squared oak sleepers, central pivot post, iron-shod fork, tilting stock, wide bow limbs, paired side winding wheels and low bolt rack, unloaded. Separate base, pivot fork, tilting stock and bolt meshes, legible moving joints, worn oak and burnished iron PBR materials. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

**Damaged edit**

> Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Show a cooled, partly burned version of this same object at the same angle. Keep its footprint, fixings and identity. Show charred wood, a break exposing grain, bent fittings and open gaps. Plain grey studio background, clear air. --ar 3:2 --raw

### P14 · Scorpion bolt

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Single thick horizontal castle crossbow bolt, square iron point, dark ash shaft, three short rigid vanes and wide nock, full side outline. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P15 · Parapet pot

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Squat soot-black iron vessel for a parapet, two opposing upright carry handles, broad pouring lip, thick hammered rim and worn flat base, empty interior visible. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 1:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P16 · Stone supply

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Low willow hamper with thick rope handles, several hand-sized angular limestone stones visible above the rim, broken weave on one corner. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P17 · Fire arrow

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. One unlit medieval signal arrow resting horizontally, dark wrapped cloth collar behind the head, pale shaft, grey feathers and a red nock, complete outline. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Straight broadside view, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P18 · Reserve tent

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Low wedge-shaped medieval field tent, weathered unbleached linen, oxblood ridge seam, opened front flaps, visible poles, pegged guy ropes and muddy canvas hem. Separate tensioned fabric mesh, reinforced hems and contact folds at each frame attachment. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P19 · Supply cart

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Empty two-wheel market cart, oak plank bed with removable slatted sides, paired long shafts, iron-rimmed spoked wheels and exposed hubs. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

**Damaged edit**

> Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Show a cooled, partly burned version of this same object at the same angle. Keep its footprint, fixings and identity. Show charred wood, a break exposing grain, bent fittings and open gaps. Plain grey studio background, clear air. --ar 3:2 --raw

### P20 · Breached doors

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Remains of a pair of oak gate leaves blown open, charred splinters leaning outward from bent iron hinge straps, wide clear central gap, cooled surfaces. Layered relief with irregular fractured edges, distinct silhouettes and natural PBR roughness variation. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P21 · Arrow supply

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Freestanding narrow willow arrow basket with a pale linen liner, closely packed grey goose flights in uneven rows and a simple loop handle. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### P22 · Gate wicket

Siege

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Small rectangular pedestrian wicket in a thick oak frame, stout iron latch at waist height, worn sill, dark vertical boards, rear hinges and visible hinge pins. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

## Town & valley

### E01 · Timber house

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Narrow two-storey river market house, warm limewash between dark oak studs, projecting upper floor, stone plinth, red clay gable roof, shuttered windows and recessed doorway. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

**Damaged edit**

> Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Show a cooled, partly burned version of this same object at the same angle. Keep its footprint, fixings and identity. Show charred wood, a break exposing grain, bent fittings and open gaps. Plain grey studio background, clear air. --ar 4:5 --raw

### E02 · Market stall

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Freestanding oak market stall with pegged table, sloping faded madder canvas roof, rolled front edge, visible tie points and open sides, empty counter. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

**Damaged edit**

> Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Show a cooled, partly burned version of this same object at the same angle. Keep its footprint, fixings and identity. Show charred wood, a break exposing grain, bent fittings and open gaps. Plain grey studio background, clear air. --ar 3:2 --raw

### E03 · Workshop

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Open-front smith’s workshop, rough limestone forge chimney at one end, oak frame, wide projecting slate roof, low work bench and open side passage. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

**Damaged edit**

> Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Show a cooled, partly burned version of this same object at the same angle. Keep its footprint, fixings and identity. Show charred wood, a break exposing grain, bent fittings and open gaps. Plain grey studio background, clear air. --ar 3:2 --raw

### E04 · Coaching inn

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Large timber-framed inn, broad cart arch passing through the ground floor, jettied upper storey, blank hanging sign, twin chimneys and uneven clay roof. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

**Damaged edit**

> Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game prop model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Render a damaged mesh variant of this 3D video game environment model in Unreal Engine 5. Show a cooled, partly burned version of this same object at the same angle. Keep its footprint, fixings and identity. Show charred wood, a break exposing grain, bent fittings and open gaps. Plain grey studio background, clear air. --ar 3:2 --raw

### E05 · Town sept

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Modest seven-sided pale limestone sanctuary, faceted slate roof, small bronze bell lantern, narrow pointed windows and shallow broad entrance steps. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E06 · Stone refuge

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Low fire-resistant stone refuge, deep vaulted open entrance with a second exit visible beyond it, buttressed ashlar sides, broad threshold and stone slab roof. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E07 · Refuge interior

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. One open-sided architectural cutaway of a limestone shelter bay, ribbed barrel vault, side bench, clear walking lane, opposing doorways, rubbed paving and two high vents. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E08 · Hilltop keep

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Compact hilltop castle on a stone terrace, stout square central keep, attached stair turret, slate roofs, low outer bailey, broad ascending stairs and a single fortified entrance. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E09 · Watchtower

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. Round limestone curtain-wall tower with conical slate roof, dark timber gallery, narrow arrow slits, two opposite entrances at wall-walk height and a broad stone foot. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E10 · Broken bridge

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game environment model for a realistic medieval RPG. One fractured pale masonry bridge span over a pointed cutwater pier, exposed rubble core, snapped parapet and surviving cobbled deck, distinct spring of the arch. Modular construction with distinct structural pieces, recessed joints, chipped edges, consistent texture scale and fully modeled openings. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E11 · River wreck

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Broken clinker-built wooden riverboat hull on its side, exposed curved ribs, iron clench nails, algae along the waterline and snapped keel. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E12 · Collapsed frontage

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Fallen timber shopfront resting at an angle, snapped posts, charred rafters and a wedge of brick rubble blocking a street, cold blackened wood with pale split ends. Layered relief with irregular fractured edges, distinct silhouettes and natural PBR roughness variation. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E13 · Market awning

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Single faded blue linen shop awning with triangular timber braces, front dowel, laced back edge and scalloped hem, viewed just above one corner. Separate tensioned fabric mesh, reinforced hems and contact folds at each frame attachment. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:1 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E14 · Market well

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Circular low limestone wellhead, rounded worn coping, two timber posts supporting a small slate canopy and a hanging oak bucket. Beveled edges, separate component geometry, believable material thickness and PBR wear at contact points. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 4:5 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E15 · Gate yard paving

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. One square sample of worn irregular pale cobbles with a narrow side drain, recessed wheel ruts, fine gravel in joints and chipped curb stones, low relief. Layered relief with irregular fractured edges, distinct silhouettes and natural PBR roughness variation. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E16 · Street rubble

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Small cluster of fallen limestone blocks, split roof slates, mortar and one broken oak brace, clean perimeter and uneven low silhouette. Layered relief with irregular fractured edges, distinct silhouettes and natural PBR roughness variation. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E17 · Valley pine

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Single mature river valley pine, asymmetrical open crown, reddish cracked bark, broken low limbs, sparse needle clusters and visible root flare. Branching plant geometry, individually readable foliage clusters, translucent leaf shaders and a clear ground contact point. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 2:3 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E18 · Bell Mound outcrop

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. Single low layered grey rock outcrop, diagonal split, eroded planes, ochre lichen and dense moss concentrated in the shaded seam. Layered relief with irregular fractured edges, distinct silhouettes and natural PBR roughness variation. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke

### E19 · Riverbank growth

Environment

Unreal Engine 5 asset viewer, a fully textured 3D video game prop model for a realistic medieval RPG. One compact botanical tuft of riverbank fern and sedge, distinct serrated fronds, bent stems and a visible root crown in a small lump of dark earth. Branching plant geometry, individually readable foliage clusters, translucent leaf shaders and a clear ground contact point. Three-quarter view, minimal perspective, one isolated asset with the entire outline in frame. Neutral grey background, broad key light, soft contact shadows, sharp silhouette. --ar 3:2 --v 9 --raw --s 40 --no text, watermark, collage, scenery, people, flames, smoke
