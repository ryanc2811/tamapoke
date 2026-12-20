# TamaPoke

> **Love Ball edition (this fork).** Based on [socquique/TamaPoke](https://github.com/socquique/TamaPoke).
> Changes: the Pokédex goes up to **#251 (Gen 1 + Gen 2)**, including Gen 2 evolutions of Gen 1 lines (Crobat,
> Steelix, Scizor...), baby Pokémon (Pichu, Tyrogue...) and branching evolutions (Eevee, Gloom, Poliwhirl,
> Slowpoke, Tyrogue pick whichever form you're missing). There's also a custom fire-sheep line, **Bumpy (#252) →
> Bumpblaze (#253) → Bumphemoth (#254)**. The first egg is always Bumpy. Its 12 animations per stage come from
> `tools/custom/bumpy_pack/` via `tools/custom_mons.py` (shinies are recoloured automatically), and it also
> uses Hop and Sit. The UI has a Love Ball look: a pink Love Ball icon and minigame ball, pink-spotted eggs
> and pale-pink menus. Gen 2 data comes from `tools/gen_gen2.py`, which reads PokeAPI's CSVs on GitHub.
> `.github/workflows/pages.yml` builds the firmware and publishes the web installer to GitHub Pages.
>
> **Play menu (Play button):** Ball (the original keep-up game), **Memory** (Simon-says with berries; trains DEF),
> **Battle** (a once-a-day wild challenge) and **Adventure** (PokeRogue-style waves with a 1-of-3 reward pick
> between waves and a boss every 10th wave). Battles are turn-based with real movesets. Each species learns
> moves from its type as it levels up and keeps the last 4, with the Gen 2 type chart (`tools/gen_moves.py` →
> `moves.h`). Care matters: a hungry or tired pet hits weaker, a happy one lands more critical hits, and a high
> bond can let it hang on at 1 HP. Wins give joy, bond, bonus XP (it levels up sooner without shortening its
> life), a daily win streak and two new medals. The Bumpy line also loves **donuts** (an extra food), and pets
> use their Attack animation on the punching bag. Battle logic is host-tested in `test/test_battle.cpp`.
>
> **Christmas update: Love Village (swipe sideways from the main screen).** The village has four places.
> The **Pokédex** works as before. The **Sanctuary** holds every Pokémon you've raised; a proper farewell
> retires your pet there instead of losing it, and you can pick any resident as your buddy ("Be my buddy!").
> In the **Nursery** a caretaker incubates eggs in real time, two at a time: common 6 h, uncommon 12 h, rare
> 24 h, legendary 48 h. Tap an incubating egg to keep it warm and hatch it 10 minutes sooner (every 30 min, up
> to 2 h per egg). The **Post Office** delivers letters written by whoever gave you the TamaPoke.
> Eggs come from a won daily battle (25%, plus 10% for each win without one, up to 75%) and from Adventure
> bosses (wave 10: 15% → wave 50+: 50%). Every Pokémon gets a personality, and the first one is the
> **Founder**. Eggs no longer hatch while the board is off.
> - **Letters:** edit `tools/sdcard/letters.txt` (the format and all triggers are explained inside), then send
>   it with `python3 tools/send_sd.py --letters tools/sdcard/letters.txt`, or copy it to the SD as
>   `/mons/letters.txt` or `/letters.txt`. Triggers include the first hatch or evolution, a number of days
>   together, a date every year, a comeback after days away, Pokédex or Sanctuary counts, and random days.
>   The file also sets the caretaker's name and lines.
> - **Caretaker art:** put a sprite pack in `tools/custom/caretaker_pack/` (same format as Bumpy's:
>   `animations.json` + `sheets/<Action>.png`; Idle is required, Nod is used for talking, at most 24 frames
>   per action) and run `tools/custom_mons.py`. It writes `p255.bin`. Without it a placeholder is drawn.
> - **Set the real date** before gifting: letters by date or day count and the New Year update wait for a
>   real time sync (Wi-Fi `WIFISSID`/`WIFIPASS`, a paired phone, or `TIME <epoch>`). Without one, the board's
>   stand-in date (1 January) would otherwise look like New Year's Day.
> - **Factory reset** (`WIPE` on the serial console) also clears the village.
> - Test commands on the serial console: `XEGG` adds an egg, `XHATCH` makes incubating eggs ready, `XMAIL`
>   reloads the letters.
>
> **A living pet first.** The game aims for roughly 35% Tamagotchi, 30% Nintendogs, 20% Pokémon, 10% Finch and
> 5% Animal Crossing.
> - **Real care, real consequences, nothing lost forever:** needs drop in real time and care mistakes count,
>   like a Tamagotchi. It only levels up while it's awake and looked after; left in the red it **loses levels**
>   (never below its current form) and, after **12 hours** in the red, it **goes to stay with Nurse El** in the
>   Sanctuary (safe, but its bond is gone) and you start again from an egg. Sickness comes from dirt or hunger
>   and is cured with medicine (Clean toolbox) or good care. With the board off its needs stop at 15 and it
>   doesn't grow. **Holiday mode** (Today → More) pauses needs, growth and neglect.
> - **Touch petting:** stroke it with your finger. Each Pokémon has a favourite spot (head scratches, cheek rubs
>   or belly rubs) that it loves more and that you discover. If it's sleepy, it can doze off while you stroke it.
> - **Cleaning toolbox** (the clean button): **sponge** for a full bath (rub to lather, rub to rinse, then
>   brush), **scoop** to tap each poo away (each one makes hygiene drop faster), **brush** for a quick groom
>   that's a little cleaner and happier, and **medicine** while it's poorly.
> - **It lives on its own:** naps when tired, asks for attention with a "!" (tap it for a big thank-you), comes
>   over when you tap the floor, and shows off tricks it has learned.
> - **Play** (game menu): toys on the floor that you flick, and it chases them. It has a favourite toy. You start
>   with a ball and a plushie; the squeaky duck and yarn ball turn up as presents on walks. **Tricks** (Sit, Wave,
>   Hop, Spin, Lie down) unlock as friendship grows. It learns each one after 5 successful tries, then shows it off.
> - **Walk** (game menu): walk together, stop and look around, open presents, meet friendly Pokémon and visit
>   places. Walks give happiness, friendship and coins.
> - **Up to three at home:** from the Sanctuary, "Live home" lets up to two more Pokémon live with your buddy.
>   They wander in the background, come over to play, sleep at the same time and become best pals. Tap them for
>   a cuddle. Making one of them your buddy swaps it with the current one. Every Pokémon keeps its own
>   personality, friendship, tricks, favourites and memories.
> - **Birthdays:** on the anniversary of its hatching there's confetti, a party hat, a gift and a memory.
>
> **Today (the heart icon on the right): optional Finch-style extras** that sit alongside the pet care and
> never replace it:
> - **Self-care goals** from `tools/sdcard/goals.txt` (`send_sd.py --goals ...`), up to 12, for daily,
>   weekdays, weekends or particular days. She can add, rename, pause, reschedule or delete them on the device.
>   Missing them never harms her Pokémon.
> - **Mood check-ins** (optional, morning and evening) with kind replies and a private mood calendar.
> - **Adventures:** energy from goals, care, play and check-ins powers short story adventures with choices that
>   grow its interests. It comes back with coins, sometimes a discovery or an egg.
> - **Breathe**, **Cuddle**, encouragement, a **Memories** scrapbook, friendship milestones, quiet hours and
>   optional reminders. New letter triggers: `[friendship:1-5]`, `[goals:N]` and `[adventures:N]`.
> - Coins are earned from Christmas, so there are savings when the Shop opens at New Year.
>
> **New Year update (opens by itself on 1 January 2027).** On New Year's Day the village grows. There's a New
> Year letter (`[date:01-01]` in `letters.txt`), a gift of 250 coins, and three new places:
> - **Coins:** daily battle (25 for a win, 8 for a loss), Adventure (3 a wave, +15 for a boss), the ball and
>   Memory games (up to 30), care (2 per feed or bath, up to 30 a day), a daily bonus of 15, and 10 per Nursery
>   hatch.
> - **Shop:** treats you give straight to your buddy (Poffin, Berry Cake, Cosy Tea, Bubble Bath, Rare Candy), a
>   Lucky Egg for the Nursery, and ten decorations. Tap once to select, tap again to buy.
> - **Home:** owned decorations appear on the main screen: left and right corners (Xmas Tree, Snowman, Plant,
>   Lamp, Bookshelf, Gift Pile), across the top (Fairy Lights, New Year Banner) and a rug under your buddy.
>   Tap to put each one out or away.
> - **Explore:** send a Sanctuary friend on a trip, from Berry Meadow (30 min) to Starlit Peak (8 h). It comes
>   back with coins, sometimes a treat (kept in the Shop bag) or an egg, a little more level and bond, and a
>   short story about what it got up to. Its personality shapes the story; Brave ones bring more coins and
>   Curious ones find more treats.
> - **The Meadow** (from the Sanctuary): up to four residents wander about together; tap one for a happy wave.
> - Test commands: `XNY` opens the New Year now, `XCOIN` adds 500 coins and `XEXP` brings a trip home.
>   `XGROW` ripens the Garden, `XWX 0-3` forces sun/clouds/rain/snow, `XSHOP` restocks the Shop and
>   `XCONTEST` allows another contest today.


[![Flash in browser](https://img.shields.io/badge/flash-in%20browser-FF6B00?logo=googlechrome&logoColor=white)](https://socquique.github.io/TamaPoke/web/)
[![MakerWorld](https://img.shields.io/badge/MakerWorld-3D%20case-00AE42?logo=bambulab&logoColor=white)](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)
![Board](https://img.shields.io/badge/board-ESP32--S3%20round%20AMOLED-E7352C?logo=espressif&logoColor=white)
![Firmware](https://img.shields.io/badge/firmware-v1.17-8A2BE2)
[![CI](https://github.com/socquique/TamaPoke/actions/workflows/ci.yml/badge.svg)](https://github.com/socquique/TamaPoke/actions/workflows/ci.yml)
![Code](https://img.shields.io/badge/code-CC%20BY--NC--SA%204.0-blue)
![Languages](https://img.shields.io/badge/languages-9-FFCB05)
[![Stars](https://img.shields.io/github/stars/socquique/TamaPoke?style=flat&logo=github&color=yellow)](https://github.com/socquique/TamaPoke/stargazers)

A gen-1-Pokémon-inspired tamagotchi for the
**Waveshare ESP32-S3-Touch-AMOLED-1.75** (round 466×466 AMOLED, CO5300 driver
over QSPI, CST9217 touch over I2C). Raise any of the 151, evolve it, train it
and complete them all (shinies included).

> **Personal, non-commercial fan project.** Code is CC BY-NC-SA 4.0 (no selling it or devices that run it); the sprites are from
> PMD SpriteCollab (CC BY-NC, Pokémon © Nintendo/Game Freak), and the 3D case is
> CC BY-NC-SA. See **[License](#license)** and **Credits**.

🔴 **3D-printed Pokéball case + print profiles → [on MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)** · flash it in your browser → **[web installer](https://socquique.github.io/TamaPoke/web/)**

## Status

Running on hardware. Implemented: the 151 + shinies animated from microSD, full
life cycle (egg by rarity → evolution → farewell/release/runaway, each gated
behind a decision dialog), bred-Pokédex with gallery, battle stats (genes +
training), retention hooks (streak / bond / medals / name), biome + real-time
backgrounds, ball minigame, training bag, animated bath, RTC with offline
progression, battery (AXP2101) and PWR button, anti-burn-in dimming,
**sound (ES8311)**, **9 UI languages (English default)**, **starter choice on
first run**, and a one-click **web installer**.

Pending: wild encounters / battle (designed, not implemented), 3D case, soak
test. See **Roadmap**.

## Game manual (the actual numbers)

A quick reference to how the game really works (values straight from the code).

### Time & leveling
- **Levels come from care, not time.** Each awake minute with every need at 40+ is a minute of growth
  (60 = 1 level); with everything at 20+ it grows at half speed; with any need at 11-19 it doesn't grow;
  with any need in the red (10 or less) or while sick it **loses** growth (a minute every 3), down to the
  level it evolved at. Asleep, on holiday or powered off it neither grows nor shrinks.
- Battles, adventures, thank-yous and other activities add bonus XP on top.
- Its **age** still runs while powered off (birthdays, farewell), catching up to **2 weeks** max.

### The four stats (0–100)
Needs: **FOOD**, **JOY**, **ENE** (energy), **HYG** (hygiene). Start 80 / 80 / 80 / 100.
While **awake**, per minute:

| Stat | Drain/min | Notes |
|---|---|---|
| FOOD | −2 | |
| ENE | −1 | −1 extra if overweight (weight > 50 → sluggish) |
| HYG | −1 | **−4 more per poop** on screen (max 3 poops) |
| JOY | −3 | **−2 extra** if FOOD < 30, **−2 extra** if HYG < 30 |

- ~**15 %/min** chance to poop (only if FOOD > 40). Poops tank hygiene fast.
- **Care slip-up** = letting any stat hit **≤ 10** (30-min cooldown so it counts once).
  Each slip-up **delays evolution by 1 level** and cools the bond.

### Shop, Garden, weather and contests

- **Shop (from New Year):** treats and the Lucky Egg are always there, plus **6 collectibles that change
  every morning** (only things you don't own yet); the first one is **25 % off**. Collectibles are
  furniture (Armchair, Pet Bed, Toy Chest, Fireplace, Fish Tank and the older decor), **backdrops** that
  replace the landscape (Cosy Room, Starry Night, Candy Land, Snow Globe, Sunset Beach), **outfits**
  (Santa Hat, Party Hat, Pink Bow, Flower Crown, Gold Crown, Bobble Hat) and toys (Squeaky Duck, Yarn Ball).
  Set things out or put them on from **Home**.
- **Outfits** are drawn in code and pinned to the top of the head in every animation frame, so they work
  on any Pokémon (on unusual shapes they can sit a little high or off-centre).
- **Weather** changes every 6 hours and follows the season (snow only in winter): clouds, rain or snow
  on the landscape, rainy walks are muddier and funnier, snowy walks more tiring and more fun.
- **Garden (from Christmas):** 3 plots. Plant a seed, water it (each watering lasts 3 h; rain and snow
  water it for you) and after 6 h of watered growth (faster in the sun) pick 4-6 berries, sometimes a
  golden harvest (+20 coins) or a spare seed. Plants never die. Seeds: start with 3 red, 1 blue, 1 green;
  more from the Market (10/15 coins) and walk presents.
- **Contest Hall (from Christmas):** one contest a day (Cuteness, Cleverness, Speed, Strength, and Style
  once the Shop is open) against 3 rivals. Your score is your care and training (up to 70) plus a
  3-tap timing show (up to 30). Prizes 50/25/12/5 coins, and a ribbon for first place.

### Food, coins and the Market
Food is no longer infinite: every feed uses one item from the **pantry** (count badges on the feed menu).
You start with 10 red, 3 blue, 3 green berries, 2 candies and 2 donuts.

- **Market** (coin bag at the end of the feed menu): red berry 5, blue/green 8, candy 12, donut 20 coins.
- **Free food, so it can never starve:** a basket of 6 red + 2 blue/green berries every day (from 7 am);
  walk presents and adventures sometimes bring berries; a daily battle win gives 2 berries; and if the
  pantry has no berries and FOOD drops below 25, Nurse El leaves 3 red berries (at most every 4 hours).
- Coins come from care, need thank-yous, daily battles, walks and the Today goals.

### Actions
- 🍎 **Berry** (3 flavors): +25 FOOD. Each species has a **hidden favorite flavor**
  → +35 FOOD, +10 JOY, ♥, bond, and it gets revealed.
- 🍬 **Candy:** +10 FOOD, +12 JOY, but **+12 weight** (fattening).
- ⚽ **Play / minigame:** +JOY, −ENE; the minigame trains **SPEED** and burns weight.
- 🥊 **Training bag:** trains **STRENGTH** (~4 hits = 1 pt, cap +18/session), tires it.
- 🫧 **Bath:** clears poops, HYG → 100.
- 👆 **Pet it:** +5 JOY + bond.
- 🌙 **Sleep:** rest — ENE **+6/min**, needs drain ~**4× slower** with floors
  (FOOD 30 / JOY 35 / HYG 45). No poops, no slip-ups, can't run away while asleep.

### Eggs & who you get (spawn odds)
- **First ever pet:** you pick a starter — **Bulbasaur / Charmander / Squirtle**.
- Hatch the egg: tap it **3×** (or wait — it hatches on its own).
- Every later egg rolls a **rarity tier** (over the ~79 base forms that come from eggs):

| Tier | Base chance | After a proper goodbye | # species |
|---|---|---|---|
| ✨ Legendary | ~3 %\* | ~10 % | 5 |
| 🔵 Rare | ~27 % | ~45 % | 27 |
| ⚪ Common | the rest | the rest | 47 |

  \* Legendaries only start appearing once you've **registered ≥ 25** Pokémon.
- A daily **streak** and high **bond** push rare/legendary odds higher.
- A clean **goodbye blesses** the next egg; a **run-away curses** it (forces Common).
- Within a tier it favors species whose **evolution line you haven't finished** (so
  all 151 are completable).
- **Shiny:** base **1 / 48** (→ **1 / 24** right after a goodbye), improved by
  streak/bond down to a best of **1 / 8**. Tracked separately in the dex.
- Every hatch rolls unique **genes** (90–110 % per stat) — no two are identical.

### Evolution
- Triggers when **level ≥ its evolution level** (16 for most base forms; ~30 for
  stone-style, ~40 for trade-style) **and every stat ≥ 40** at that moment.
- **Never automatic** — a button appears and **you tap to witness it** (with a
  flicker between the old and new form). Each **slip-up delays it by 1 level**.
- You can **decline** ("keep form"); it re-offers at the next level.
- *Eevee* branches toward whichever evolution you're still missing.

### The three endings (you choose & witness each — none auto-fire)
- 💛 **Farewell** — when it's a **final form** that has lived **3 days**. A button
  appears; triggering it **blesses your next egg**. You can **postpone** ("stay
  together", re-offered in a day). The good ending.
- 💔 **Run-away** — if you let **all four stats sit at 0 for a full hour**. A single
  act of care cancels it. It **curses the next egg** (forces Common). The sad ending.
- 👋 **Release** — long-press the creature to let it go on your terms (neutral). *Love Ball edition: turned off, so stroking and bathing can never trigger it; build with `-DTP_ALLOW_RELEASE=1` to bring it back.*

After any ending, a **new egg** appears.

### Bonds, streaks, medals, Pokédex
- **Streak** (player-wide, survives across pets): first care each real day; milestones
  at **3 / 7 / 30 / 100** days; skipping a day breaks it.
- **Bond** (per pet, resets on hatch): grows with affection (**cap +8/day**), cools on
  neglect. Both streak & bond improve egg/shiny odds.
- **8 medals** (Lv10/25/50, favorite berry found, 7-day streak, max bond, final form,
  "fit" = weight 0 & no slip-ups), per-pet + a global counter.
- **Pokédex:** raising a species registers it; **151 + shinies** to complete.

### Battle stats
ATK / DEF / SPD = real **Gen-1 base** × genes + level + training (STRENGTH ← bag,
SPEED ← minigame, DEFENSE ← 12 h of unbroken good care). *(Battles: on the roadmap.)*

## Hardware

- Board: [ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
  — get the **Standard** (no case) or **-G** (GPS, also fits) version; **not the "-B"**
  (ships with a protective case that won't fit). The separate "1.75**C**" is a different board.
  - **Where to buy**: [Waveshare store](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm) (often on backorder), or the **-G** on Amazon — TamaPoke leaves the GPS unused, the board is otherwise identical: 🇺🇸 [.com](https://www.amazon.com/dp/B0F7XWWMJW?tag=capsuleradar-20) · 🇪🇸 [.es](https://www.amazon.es/dp/B0F7XWWMJW?tag=capsuleradar-21) · 🇩🇪 [.de](https://www.amazon.de/dp/B0F7XWWMJW?tag=capsulerada03-21) · 🇬🇧 [.co.uk](https://www.amazon.co.uk/dp/B0F7XWWMJW?tag=capsulerada0d-21) · 🇮🇹 [.it](https://www.amazon.it/dp/B0F7XWWMJW?tag=capsulerada08-21) · 🇫🇷 [.fr](https://www.amazon.fr/dp/B0F7XWWMJW?tag=capsulerada0e-21) · 🇯🇵 [.co.jp](https://www.amazon.co.jp/dp/B0F7XWWMJW?tag=capsuleradar-22) · 🇨🇦 [.ca](https://www.amazon.ca/dp/B0F7XWWMJW?tag=capsulerada09-20). Optional battery — 1100 mAh protected LiPo, MX1.25 plug: 🇪🇸 [.es](https://www.amazon.es/dp/B0F1FGZQS5?tag=capsuleradar-21) · 🇺🇸 [.com](https://www.amazon.com/dp/B0F1FGZQS5?tag=capsuleradar-20) · 🇮🇹 [.it](https://www.amazon.it/dp/B0F1FGZQS5?tag=capsulerada08-21) · 🇫🇷 [.fr](https://www.amazon.fr/dp/B0F1FGZQS5?tag=capsulerada0e-21) (DE/UK: that exact pack is not listed — search for a *protected* 3.7 V LiPo, ~1100 mAh, size **102540**, 1.25 mm micro-JST plug) — check plug polarity against the board first. <sub>Amazon links are affiliate links; as an Amazon Associate I earn from qualifying purchases.</sub>
  - **MicroSD card** (holds the sprite set — any small, class-10 card works): 🇪🇸 [.es](https://www.amazon.es/s?k=microsd+32gb&tag=capsuleradar-21) · 🇺🇸 [.com](https://www.amazon.com/s?k=microsd+32gb&tag=capsuleradar-20) · 🇩🇪 [.de](https://www.amazon.de/s?k=microsd+32gb&tag=capsulerada03-21) · 🇬🇧 [.co.uk](https://www.amazon.co.uk/s?k=microsd+32gb&tag=capsulerada0d-21) · 🇮🇹 [.it](https://www.amazon.it/s?k=microsd+32gb&tag=capsulerada08-21) · 🇫🇷 [.fr](https://www.amazon.fr/s?k=microsd+32gb&tag=capsulerada0e-21) · 🇯🇵 [.co.jp](https://www.amazon.co.jp/s?k=microsd+32gb&tag=capsuleradar-22) · 🇨🇦 [.ca](https://www.amazon.ca/s?k=microsd+32gb&tag=capsulerada09-20)
- Round 466×466 AMOLED, **CO5300** driver (QSPI, 80 MHz)
- Capacitive touch **CST9217** (I2C, address 0x5A)
- **AXP2101** (power management + battery + PWR button), **PCF85063** (RTC),
  microSD slot, **ES8311** audio codec (→ amplifier → external speaker on the
  MX1.25 connector)
- Pins taken from the [official Waveshare repo](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75) (see `pin_config.h`)

## Libraries (Arduino IDE / arduino-cli)

| Library | Author | Use |
|---|---|---|
| GFX Library for Arduino (`Arduino_GFX`) | moononournation | CO5300 over QSPI + framebuffer in PSRAM |
| SensorLib | Lewis He | CST9217 touch + PCF85063 RTC |
| XPowersLib | Lewis He | AXP2101 PMU (battery, brightness, PWR button) |
| U8g2 | olikraus | CJK glyphs (`unifont_t_japanese3`, the only Japanese subset that also carries `！？。、「」`; `unifont_t_korean2` for Hangul, 2350 syllables against korean1's 478); only the font data is used, not its display driver |
| ESP_I2S (bundled in the ESP32 core) | Espressif | I2S to the ES8311 codec |

## IDE setup / build

- Board: **ESP32S3 Dev Module** · Flash **16MB** · PSRAM **OPI PSRAM**
  (required: the 466×466×16-bit framebuffer ≈ 434 KB lives in PSRAM) ·
  Partition Scheme with FAT (e.g. `16M Flash (3MB APP/9MB FATFS)`) ·
  USB CDC On Boot **Enabled**

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" .
arduino-cli upload -p /dev/cu.usbmodemXXXX --fqbn "$FQBN" .
```

### Alternative board: Guition / Sunton ESP32-S3-4848S040

The firmware also targets the **ESP32-S3-4848S040** panel (4.0" IPS 480×480,
**ST7701S** RGB + **GT911** capacitive touch). Select it with a build flag —
the pin/capability layer in `board.h` / `pin_config.h` swaps the QSPI/CO5300 display and the
CST9217 for the RGB panel and the GT911:

```bash
arduino-cli compile --fqbn "$FQBN" \
  --build-property "compiler.cpp.extra_flags=-DBOARD_GUITION_4848S040" .
```

This board has no AXP2101, no battery, no PCF85063 RTC, no ES8311 and no SDMMC
slot, so those features degrade to no-ops (clock comes from the last save,
sound off). Its microSD slot is SPI (slower sprite loads than SDMMC); the card
must be FAT32, as it is never auto-formatted on this board. SD support there is
untested on hardware; without a card the sprites come from flash. In the Arduino IDE set the same flag
under *Extra ESP32 compile flags*. Details in `board.h`.

### Alternative board: Waveshare ESP32-S3-Touch-AMOLED-1.75C (experimental)

The firmware also targets the **ESP32-S3-Touch-AMOLED-1.75C** (same 466×466
CO5300 panel and CST9217 touch, aluminium case, 32 MB flash, **no microSD** and
no PCF85063 RTC). Select it with a build flag and its own partition table;
the script does both:

```bash
tools/build_175c.sh --out ./out          # -DBOARD_AMOLED_175C=1 + boards/175c/partitions.csv
tools/build_spritefs.sh ./out/storage.littlefs.bin
tools/flash_175c.sh --port /dev/ttyACM0 --out ./out
```

Sprites live in a LittleFS partition in flash (151 normal forms; shinies fall
back to the normal sprite), the clock is a software clock set from the clock
screen, and the 1.75C adds a triple-PWR pocket screen lock, BOOT-button mute
and more reliable strength-training taps. The default build is still the
original 1.75. Details, pins and flashing in [`PORTING.md`](PORTING.md).

### Alternative board: SpotPear 1.28" AI Ball (experimental)

The SpotPear **"AI Voice Robot Ball"** (ESP32-S3 N16R8, round 1.28" **GC9A01A**
240×240 SPI LCD, **CST816D** touch, ES8311 + speaker, microSD, battery) runs
TamaPoke too. Select it with a build flag:

```bash
arduino-cli compile --fqbn "$FQBN" \
  --build-property "compiler.cpp.extra_flags=-DBOARD_SPOTPEAR_BALL128" .
```

The panel is half the size of the AMOLED's, and this port doesn't redesign the UI.
The unchanged 466 layout is drawn into a 480×480 PSRAM canvas, and every frame
is shrunk 2:1 (each 2×2 block averaged into one pixel) on its way to the panel;
touch points are scaled back up ×2. Everything works, but text is small.
A native 240 px layout is a possible follow-up. A frame flush (shrink + SPI at
80 MHz) takes about 38 ms (49 ms at 40 MHz), well inside the game's 85–100 ms
frame period, so it runs at the same pace as on the AMOLED.

What degrades: there is no AXP2101 and no PCF85063, as on the Guition, so the
clock comes from the last save. The battery gauge at the top of the screen
reads the battery from an ADC pin with the same table as the stock XiaoZhi
firmware, and shows the charging bolt. The ball can't tell whether USB is
plugged in, so the firmware treats it as always on USB (no light sleep, no
low-battery saving or shutdown). The power button isn't wired up yet. Sound,
the microSD sprites and saving work as on the original board.

Sprites: put a microSD card in the ball and send them over USB with
`python3 tools/send_sd.py --port <port>` (see below), or use the web
installer's "Load sprites" button.

**Flashing replaces the stock XiaoZhi firmware entirely** (no voice/AI). Back
it up first if you may want it back, and erase once so its OTA data can't boot
the old app slot:

```bash
esptool.py --chip esp32s3 -p <port> read_flash 0 0x1000000 xiaozhi-backup.bin
esptool.py --chip esp32s3 -p <port> erase_flash
arduino-cli upload -p <port> --fqbn "$FQBN" \
  --build-property "compiler.cpp.extra_flags=-DBOARD_SPOTPEAR_BALL128" .
```

Pins and details in `board.h`.

### Easiest install: the web installer

`web/index.html` flashes the firmware (ESP Web Tools) and pushes the sprites to
the SD over Web Serial, no Arduino needed. Serve it over HTTPS or `localhost`
(secure context) and open it in **Chrome/Edge**. See [`web/README.md`](web/README.md).

### Generate and load the sprites yourself

All sprites come from **[PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)**
(CC BY-NC). You can regenerate the whole set and load it onto your board with the
pipeline below — the firmware accepts files over USB (PUT protocol with per-block
ACK), so you don't have to remove the card. It has to be FAT32: if the board can't
read it, the [web installer](https://socquique.github.io/TamaPoke/web/) offers to
format it (that erases the card). The board never formats a card by itself.

```bash
python3 tools/pack_pmd.py       # fetch + pack PMD sprites: the 151 + shiny -> tools/sdcard/mons/p[s]NNN.bin
python3 tools/make_thumbs.py    # Pokédex thumbnails (from the PMD sprites) -> thumbs.bin
python3 tools/send_sd.py        # send tools/sdcard/mons/* to the board's SD over USB
```

To make the **one-click web-installer bundle** instead of sending over USB:

```bash
python3 tools/pack_bundle.py    # bundle tools/sdcard/mons/* into web/sprites.pak
```

Then load it from the web installer's **"Load sprites"** button (or `send_sd.py`
above). `pack_pmd.py` also takes individual dex numbers, e.g. `pack_pmd.py 7 25`.
(~40 MB total, all PMD. Versioned under `tools/sdcard/`.)

## How to play

On first run you **choose a starter** (Bulbasaur / Charmander / Squirtle). After
that you start with an **egg**. Tap it 3 times or wait and it hatches. From then
on, care for your companion:

**Four stats** that decay: **FOOD**, **JOY**, **ENE** (energy), **HYG** (hygiene).
If one bottoms out it counts as a *slip-up*.

**Buttons (bottom arc, icons):**
- 🍎 **Feed** → food menu: 3 berries (each species has a hidden favourite that
  gives a bonus) and a candy (+happiness but it fattens; weight makes it sluggish).
- ⚽ **Play** → the pokeball minigame (trains SPEED).
- 🌙 **Light** → sleep/wake (recovers energy, dims the screen). While asleep,
  needs decay much slower (rest).
- 🫧 **Bath** → a foam scene that cleans up the poops.

**Touch gestures:**
- Tap the creature = pet it (+happiness, bond).
- Horizontal swipe = open the **Pokédex / gallery**.
- Vertical swipe up = open the **stat card** (4 pages: Profile / Battle / Medals /
  Progress; swipe between them; tap the name on Profile to rename; on Battle the
  "Train strength" button opens the bag).
- Swipe down = **set the clock** and pick the **language** + sound on/off.
- Long press (3 s) on the creature = **release** dialog (off in the Love Ball edition, see above).

**Physical PWR button:** short = screen on/off · long (4 s) = full power-off
(the RTC stays alive, so time passes even while it's off).

## Decisions: you choose, and you watch

The three life-cycle endings and evolution **don't happen on their own** — when
the conditions are met a button appears and you tap it (so you're present to
witness it), each opening a two-option dialog:

- **Evolution** (red button): *Evolve* (epic animation: halo, rays, sparkles and
  a **flicker between the old and new form**) or *Keep form* (re-offered next level).
- **Farewell** (gold button, final form + 3 days): *Say goodbye* (warm farewell,
  rising hearts → new egg) or *Stay together* (keep your companion; re-offered in
  a day). Tension: a maxed-out friend vs. completing the Pokédex.
- **Runaway** (12 h awake with a need in the red): a somber "feels abandoned" ending in the rain. It goes
  to live with Nurse El in the Sanctuary (bond reset, one friendship level lost) and a common egg arrives.
  Looking after it properly for a moment (every need 30+) resets the countdown.

## Sprites: PMD SpriteCollab everywhere

- **PMD SpriteCollab** (everything — main screen, stat card, minigame **and the
  Pokédex grid + detail view**): behaviour sprites — `tools/pack_pmd.py` packs
  actions (Idle, Walk L/R, Sleep, Eat, Hurt, Attack, Pose, Nod, DeepBreath) into
  the multi-action **TPK2** format (`/mons/pNNN.bin`). The engine in `TamaPoke.ino`
  makes the creature wander, gesture, curl up to sleep, chew and wince. Anchored by
  the feet (lowest content row), not the canvas. The Pokédex thumbnails
  (`thumbs.bin`, TPTH) are derived from these by `tools/make_thumbs.py`.
- **In-house workshop** (`tools/sprites.py`): 9 primitive-drawn sprites as a
  no-SD fallback + the UI icons. Generates `species.h`. Preview in
  `tools/sheet.png`, emit with `python3 tools/sprites.py emit`.

`sdmon.h/.cpp` loads the PMD sprites into PSRAM (`PmdMon` for TPK2) plus the
thumbnails (`SdThumbs`). `SdMon` (TPK1) remains as a dormant legacy fallback only.

## Pokédex and species data

`tools/dex_data.py` is the **single source**: name, slug, type (accent colour +
background biome), evolution line with gen-1 levels, rarities and starters.
`tools/dex_stats.py` has the real base stats (from PokéAPI). `tools/gen_names.py`
pulls the **official localized names** from PokéAPI into `tools/dex_names.py`
(only French and German differ in gen 1; Spanish, Italian and Portuguese use the
English ones). `gen_dex.py` emits `dex.h` (the `DEX_TBL[152]` table plus the
per-language name tables and the `dexName()` accessor). The pet's identity is its
Pokédex number (persisted in NVS).

- **Evolution** gen-1 style (levels 16/36/…; stones ≈30, trade ≈40; Eevee
  branches to whichever evolution you're missing). Each slip-up delays it 1
  level; it won't evolve with any stat < 40 or while asleep.

## Battle stats and training

Each creature has ATK/DEF/SPD = real gen-1 base × **genes** (90–110 %, rolled at
hatch) + level + **training**:
- SPEED ← the minigame
- DEFENSE ← sustained good care (12 h with no slip-ups)
- STRENGTH ← the training bag (whacking)

Shown on the Battle page of the stat card. The (hidden) weight goes up with candy
and burns off with training.

## Retention: streak, bond, medals, name

- **Streak** (the player's, persists across creatures): the first care of each
  real day advances the streak; 3/7/30/100 milestones are celebrated; skipping a
  day breaks it. Flame badge on the main screen.
- **Bond** (the creature's): rises slowly with care and petting, drops with slip-ups.
- **Medals** for the individual (level, berry, streak, bond, final form, fit) +
  a global counter. Medals page of the stat card.
- **Name**: touch keyboard; the nickname rules the header and the card.

High streak and bond **improve the egg roll** (rarity and shiny): caring well
always pays off.

## Life cycle, eggs by rarity, languages

The life cycle lasts **3 days** of play. Three endings (all leave a new egg):
**farewell** (final form + 3 days), **release** (long press), **runaway** (12 h
awake with a need in the red). Each bred species is recorded in the **bred Pokédex**
(normal and shiny separately).

The egg rolls rarity over the ~79 base forms (47 common / 27 rare / 5 legendary),
**biased towards the lines you're missing** (all 151 are completable), blessed by
a farewell and punished by a runaway. Legendaries only with 25+ registered.
**Shiny** 1/48 (better with streak/bond/farewell).

**Languages:** the UI ships in 9 languages — English (default), Spanish, French,
German, Italian, Portuguese, Japanese, Korean and Dutch — switchable from the settings
screen (swipe down).
**Pokémon names are localized too**: French, German, Japanese and Korean show
the official names (Bulbizarre, Bisasam, フシギダネ, 이상해씨...). Spanish, Italian,
Portuguese and Dutch use the English ones, which is what those regions officially use
for gen 1. Nidoran♀/♂ read ニドランF/M in Japanese and 니드런 암/수 in Korean: no
U8g2 unifont subset carries ♀ or ♂, so each language picks its own substitute.

## Backgrounds: biome + real time

The idle screen paints the sky from the **RTC's real time** (dawn / day / dusk /
night with moon and stars) and the ground from the **type's biome** (meadow,
beach, forest, volcano, mountain, snow). Sleeping forces night.

### Optional: network time and timezone

Out of the box nothing changes: you set the clock by hand on the clock screen
and no radio is switched on. If you want, the clock can also set itself, over
the USB serial console (115200):

- **Wi-Fi NTP:** `WIFISSID <name>` and `WIFIPASS <password>` (kept in the
  board's NVS, never in the firmware), then `WIFISYNC`. After that it syncs on
  every boot and turns Wi-Fi off again.
- **Phone over Bluetooth:** `BTPAIR`, then pair **TamaPoke** in the phone's
  Bluetooth settings. It reads the phone's time and, from then on, listens for
  45 s at boot if Wi-Fi isn't set up or fails.
- **Timezone:** network time is UTC, so also set your zone, e.g. `TZ JST-9` or
  `TZ CET-1CEST,M3.5.0,M10.5.0/3` (POSIX format; saved, `TZCLR` removes it).
  Without a zone the clock behaves as before. A board whose clock was set by
  hand needs setting once more after choosing a zone.

Details in [`TIMESYNC.md`](TIMESYNC.md).

## Layout

- `TamaPoke.ino` — init, game loop, render of every screen, gestures, serial console, audio
- `pet.h` / `pet.cpp` — pet state and logic (stats, evolution, life cycle, streak/bond/medals, NVS)
- `sdmon.h` / `sdmon.cpp` — TPK1 (animated) and TPK2 (PMD) sprites + thumbnails, and file reception over USB (PUT/LS)
- `rtcbat.h` / `rtcbat.cpp` — PCF85063 RTC + AXP2101 PMU (battery, brightness, PWR button)
- `audio.h` / `audio.cpp` — ES8311 + I2S + Game-Boy-style tone synth (non-blocking task)
- `i18n.h` / `i18n.cpp` — the 9-language string tables
- `dex.h` — GENERATED (`gen_dex.py`): the 151 table
- `species.h` — GENERATED (`sprites.py`): fallback sprites, UI icons, colours
- `pin_config.h` — the board's official pins
- `tools/` — pipeline: `dex_data.py` (data), `dex_stats.py`, `dex_names.py` +
  `gen_names.py` (localized names), `gen_dex.py`,
  `sprites.py` (workshop), `pack_pmd.py` / `make_thumbs.py`
  (packers), `pack_bundle.py` (web bundle), `send_sd.py` (SD upload), `touch_log.py`
- `tools/sdcard/mons/` — the generated .bin files (animated, shiny, PMD, thumbnails)
- `web/` — the browser installer (ESP Web Tools + Web Serial sprite loader)

## Battery

A battery icon and percentage sit at the top of the pet screen and on the clock/settings screen (swipe down).
While charging, the icon shows a bolt and the number stays visible. The figure comes from a typical single-cell
LiPo discharge curve (`batcurve.h`) over a smoothed
voltage, and only goes down while discharging; on USB or while charging the PMU's own E-gauge is used. When the
smoothed voltage stays under 3.30 V for 30 s the pet is saved and the PMU powers off (not in the first 30 s
after boot); the PMU itself is set to cut at 3.1 V as a backstop.

What the firmware does to save power (the policy is in `power.h`, covered by `test/test_power.cpp`):

- **Frame rate follows activity.** 10 fps while you interact; 6.7 fps after 1 min without touching;
  4 fps when the screen dims (90 s); 1 fps when it is almost off (5 min); 2 fps while the pet sleeps and
  nobody touches it. The ball minigame keeps its 85 ms step. Over 10 idle minutes this sends about 68 % fewer
  frames to the panel (each one is a full redraw plus a 434 KB QSPI transfer).
- **Static screens are not redrawn.** Keyboard, clock, card pages 2-4 and the starter choice are painted once
  and again only when something on them changes.
- **Light sleep when nobody is looking.** With the screen off, or almost off (5 min), and on battery, the CPU
  sleeps until the next frame or 200 ms; a touch wakes it at once. With USB connected it never sleeps (the
  serial port for the SD card stays available), and USB is checked right before each sleep.
- **Speaker amplifier only when it can be used.** It is off while the pet sleeps and while the screen is dimmed
  or off; a sound requested meanwhile (e.g. "ready to evolve") switches it on for 4 s, and sounds wait 50 ms
  after a power-up so the start is not cut.
- **Low battery (< 20 %, not charging):** brightness capped (100, then 60 under 10 %) and frames twice as slow.
- **Battery reads over I2C** every 10 s instead of 2 s when the screen is off or almost off.
- The pet walks by real time, so lower frame rates do not slow it down.

## Serial console (115200, debug)

`STATS` (full state) · `SPEC <dex>` (change species) · `LVL <n>` · `HATCH` ·
`SHINY` · `NICK <x>` · `BYE` / `RUN` (farewell / runaway) · `ABANDON` (force the
runaway-ready state) · `WIPE` (factory reset → new game) · `BEEP` (audio test) ·
`REG` (Pokédex) · `EGGS` (simulate 20 eggs) · `GAL` (gallery) · `CAREDAY` ·
`TIME <epoch>` / `RTCSET <epoch>` · `TZ <posix>` / `TZ?` / `TZCLR` (timezone) · `WIFISSID` / `WIFIPASS` / `WIFISYNC` / `WIFI?` / `WIFICLR` (NTP) · `BTPAIR` / `BTSYNC` / `BT?` / `BTCLR` / `BTHEAP [n]` (phone time over Bluetooth; see [`TIMESYNC.md`](TIMESYNC.md)) · `HEALTH` (uptime + heap for the soak test) ·
`LS` / `PUT` (SD files).

To test fast: lower `PET_TICK_MS`, `MINUTES_PER_LEVEL` and `FAREWELL_AGE_MIN` in `pet.h`.

## Roadmap

- **Wild encounters / battle** — designed (see project memory): resolution by
  ATK/DEF/SPD with PMD Attack/Hurt animations, trainer rank as endgame. Style
  still to pick (auto / timing / turn-based).
- **Soak test** 24–48 h (instrumentation ready: `HEALTH` command/heartbeat).

*(Done: 3D-printed case [published on MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi); repo public with the browser installer + one-click sprite bundle.)*

## Community forks

- **[TamaPoke — Expanded](https://github.com/ShadowEnemyx/TamaPoke/tree/tamapoke-expanded-update)** by **ShadowEnemy** — a substantial community fork (different author/branch): a full **type-matchup battle system**, all **151 + shinies** with a **Pokédex / collection box** and daily goals, **6 UI languages**, **ES8311 sound**, starter choice and a one-click web installer. Worth a look. 🎮
- **[TamaPoke](https://github.com/DylanPDao/TamaPoke)** by **DylanPDao** — another substantial fork: **gym battles** and **LAN battles** between two devices, **movesets**, a **party + box** system, an **EV/IV** stat system, and coverage extended **up to Gen 3 (386)**. Keeps the PMD sprite pipeline. 🏆
- **[TamaPoke — Life sim](https://github.com/Mu-Muu/TamaPoke)** by **Mu-Muu** — a gentle, battle-free fork: **all 1025 species** with regions that unlock in order and evolution by age; instead of fights, a **sports tournament** (11 events) and **gyms as 3-on-3 team sports** with badges, the Elite Four and a Champion; **activities by type** (fishing, orchard, mining, treasure hunts) and **Mega Evolution**; **friends**: two boards play together side by side, **trade farm Pokémon** face to face, send postcards and gifts from afar, and **invite each other's Pokémon to stay** for a day, a sleepover or a work day; real **weather**, a farm and album, **nine languages** with the official Pokémon, gym leader and badge names, points from **chess.com** games, optional **Stack-chan** voice control, its own web installer, and a **[website with a player's guide](https://mu-muu.github.io/TamaPoke/guide/)**. 🌱
- **[TamaPoke — Precious Edition](https://github.com/foulusama37/TamaPoke)** by **foulusama37** — an expanded fork: **all 1025 species** across **9 regions** with gyms and rematches, a turn-based **battle system** with moves and items, adventures, **trading and battles between two boards** over radio, **8 languages**, releases with the firmware and an SD card pack, and a manual in English and Portuguese. ⚔️

## Credits

All sprites: [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
(community, CC BY-NC). Base stats: [PokéAPI](https://pokeapi.co). Pokémon is a ™ of
Nintendo / Game Freak / The Pokémon Company. Non-commercial, personal-use project.
Full list in [`CREDITS.md`](CREDITS.md). Version history in
[`CHANGELOG.md`](CHANGELOG.md) — most of the fixes there came from people
who built one and reported what they found.

## License

- **Source code** (firmware + tooling): **[CC BY-NC-SA 4.0](LICENSE)**. You can build, modify and fork it, but not sell it or devices/kits that run it, and forks keep the same license. Versions up to v1.21 were MIT and stay MIT.
- **Sprites & names**: © Nintendo / Game Freak / The Pokémon Company; pixel art
  from [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab) (CC BY-NC 4.0).
  **Non-commercial use only.**
- **3D-printed case**: remix of *"Pokeball"* by **yoyothechicken**
  ([MakerWorld #839922](https://makerworld.com/es/models/839922-pokeball)),
  licensed **CC BY-NC-SA**, and shared here under the same terms.

This is an unofficial fan project, not affiliated with or endorsed by Nintendo.
