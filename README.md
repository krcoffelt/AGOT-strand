# AGOT Strand

A fan-made game project set at the First Battle of Tumbleton. The Unreal project covers the siege, town exploration, mounted flight and ground combat. A separate browser prototype runs on Three.js and Vite.

## Explore Tumbleton

![Tumbleton town preview](outputs/Tumbleton/Detail/Town-checkpoint.png)

- [Unreal setup, controls and launch options](unreal/Strand/README.md)
- [Town walk and map controls](unreal/Strand/TUMBLETON-MAP.md)
- [Battle scenario](unreal/Strand/FIRST-TUMBLETON.md)
- [Town modeling references and Midjourney prompts](outputs/Tumbleton/Town-Models/Midjourney.md)

Open `outputs/Tumbleton/Town-Models/index.html` locally to compare 64 reference renders. The screenshots and videos in `outputs` document different stages of development and may differ from the current build.

## Run the browser prototype

Install Node.js with npm, then run these commands from the repository root.

```sh
npm ci
npm run dev
```

Open the local URL Vite prints. Use `npm run build` for a production build and `npm run preview` to serve it locally.

## Build the Unreal project

Open [Strand.uproject](unreal/Strand/Strand.uproject) in Unreal Engine 5.9 on Windows. Follow the [first-run instructions](unreal/Strand/README.md) to compile the C++ modules and import generated materials. After building, use `unreal/Strand/Play-Tumbleton.cmd` for the battle or `unreal/Strand/Play-Town-Test.cmd` for a town walk.

The public source snapshot excludes purchased and separately installed asset packs, local cast data, editor caches and compiled binaries. Some visuals and asset baking steps require additional local content. The [field handoff](tools/field/HANDOFF.md) describes local scan dependencies.

## Repository guide

The `main` branch contains the integrated development build. The [strand branch](https://github.com/krcoffelt/AGOT-strand/tree/strand) preserves the earlier siege checkout with its local changes. Both are publication snapshots. Older working notes can refer to other local checkouts or branches.

- `src` and `public` contain the browser prototype and runtime assets.
- `unreal/Strand` contains the UE project, tests, art and import scripts.
- `tools` contains asset generators, baking tools and simulation utilities.
- `outputs` contains visual studies, gameplay captures and reference materials.

## Credits

See the [source model notes](assets-src/README.txt), [prop credits](public/models/props_credits.txt), [texture license](public/textures/LICENSE.txt) and [sound sources](unreal/Strand/Art/Sound/SOURCES.md). This is an unofficial fan project. Third-party assets remain subject to their respective terms.

