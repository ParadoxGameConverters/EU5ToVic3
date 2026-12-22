# EU5ToVic3-docs

Tools that keep the Vic3 side of EU5ToVic3 in step with the installed Victoria 3. They are Python 3 scripts. Re-run them
after every Vic3 patch, and never hand-edit the files they generate.

- `tools/blankmod_tools/gen_state_regions.py` regenerates `EU5ToVic3/Data_Files/blankMod/output/map_data/state_regions`:
  vanilla state regions with the inland impassable provinces of the listed states made passable. `--check` only reports.
  With numpy and Pillow installed it reads the sea coast from `provinces.png`, which finds more of it than
  `configurables/province_adjacencies.txt`; install them before regenerating (`pip install --user numpy pillow`).
- `tools/blankmod_tools/loc_key_collisions.py` reports loc keys whose hash collides with one of Vic3's (Vic3 then keeps one
  text and logs "Localization key hash collision"). Run it after touching blankMod's localization; pass a converted mod's
  `localization` folder to check a whole conversion.
- `tools/blankmod_tools/pdx.py`: the Paradox-script reader and paths it uses. Set `VIC3_GAME` if Vic3 isn't at the
  default Steam path.

The tools came from EU4ToVic3's copy (`EU4ToVic3-docs/tools/blankmod_tools`), which was vendored from here.
