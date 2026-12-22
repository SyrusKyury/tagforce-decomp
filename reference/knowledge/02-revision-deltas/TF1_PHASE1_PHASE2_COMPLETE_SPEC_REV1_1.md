# Yu-Gi-Oh! GX Tag Force 1 EU
# Complete Phase 1 + Phase 2 Modding Architecture Specification

**Status:** static reverse-engineering specification, revision 1.1, consolidated after Phase 1 (data-driven card model) and the deeper Phase 2 pass (action/control, play/summon lifecycle and effect-registration context).  
**Primary goal:** enable **new-card insertion** in PSP Modding Studio without requiring 100% semantic recovery of every internal routine.  
**Target build:** European Tag Force 1 assets supplied during the research.  
**Runtime status:** the conclusions below are primarily static proofs. Where runtime validation in PPSSPP has not been performed, that is stated or reflected in the confidence wording.

**Revision 1.1 delta:** the generic action namespace is now mapped substantially further (Attack, Flip Summon, battle-position changes and Surrender), the four main effect groups are proven to be runtime effect-context categories rather than card-type tables, `slot3/slot4` are sequenced lifecycle stages with persisted results in the effect context, and the eight secondary registration surfaces are separated into response/chain, battle-timing, phase/turn and general-provider families.

---

## 0. Target binaries and terminology

### 0.1 Primary sources

| Artifact | Size | SHA-256 |
|---|---:|---|
| `libduel_eng.prx` | 1,470,794 | `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91` |
| decrypted `EBOOT.elf` | 1,103,694 | `3f519d74348a1ec05c66c35624e00d7b2c56ab177cc29282ea4b8da085bb17b5` |
| vanilla `cardinfo_ita.ehp` | 1,148,544 | `92c8febd33f1f410d0be358ebf6f6d3c5ba1d8d6f5de3a51897bd03867bddbfa` |

The supplied project also contains the other localized `cardinfo_*.ehp` archives and the relevant PRXs (`libduel_mgr`, `libfield`, `libdeck`, `libselect_card`, `libshop`, etc.).

### 0.2 Address notation

- `EBOOT:0x...` means a virtual address in the decrypted EBOOT.
- `libduel_eng:0x...` means a virtual address in the duel-engine PRX.
- Function names in this document such as `card_has_genre()` or `build_summon_context()` are **reverse-engineering labels**, not original Konami symbols.

### 0.3 Confidence language

| Label | Meaning |
|---|---|
| **Verified / very high** | Directly demonstrated by binary layout, exact bit manipulation, exact table lookup, or multiple mutually supporting call paths. |
| **High** | Strong static evidence; semantic name is highly likely but may not be the original internal terminology. |
| **Operational contract** | The exact symbolic meaning may remain unknown, but behavior is understood well enough to use safely in the modding design. |
| **Open** | Insufficient evidence to name or generalize without risking a false claim. |

---

# Part I — Phase 1: Data-driven card model

## 1. Phase-1 conclusion

Tag Force 1 does **not** store a card as one monolithic record. It uses an external numeric `Card ID` as the join key across multiple independent systems:

```text
External Card ID
      |
      +--> CARD_IntID --> internal record index
      |                         |
      |                         +--> CARD_Prop
      |                         +--> CARD_Genre
      |                         +--> CARD_Pass
      |                         +--> localized text/index/sort tables
      |
      +--> artwork index (cardh/cardm)
      |
      +--> native play/summon/effect logic in EBOOT/PRX
```

This is the central Phase-1 design rule for the patcher: **new-card insertion is a coordinated multi-resource operation keyed by Card ID**.

---

## 2. `cardinfo_ita.ehp` container

The vanilla Italian archive is an `EHP03` archive. The EBOOT resolves its members by **ASCII member name**, not by fixed physical offsets inside the archive.

### 2.1 Vanilla members

| Member | Size (bytes) |
|---|---:|
| `CARD_Desc_I.bin` | 915,728 |
| `CARD_Genre.bin` | 14,880 |
| `CARD_Indx_I.bin` | 19,848 |
| `CARD_IntID.bin` | 5,916 |
| `CARD_Name_I.bin` | 97,132 |
| `CARD_Pass.bin` | 9,920 |
| `CARD_Prop.bin` | 19,840 |
| `CARD_SamePict_I.bin` | 150 |
| `CARD_Sort_I.bin` | 4,960 |
| `CARD_Top_I.bin` | 110 |
| `DLG_Indx_I.bin` | 2,948 |
| `DLG_Text_I.bin` | 56,692 |

There are 12 members.

### 2.2 Symbolic archive lookup vs numeric record lookup

The EBOOT loader around `0x471A0..0x47420` resolves names such as:

```text
CARD_Name_I.bin
CARD_Indx_I.bin
CARD_Desc_I.bin
CARD_Prop.bin
CARD_IntID.bin
...
```

and stores the resulting pointers in a global database root.

Once loaded, individual cards are **not** looked up symbolically. They are selected numerically through the external-to-internal mapping.

This distinction is critical for safe expansion:

- repacking the EHP may move member data physically, because members are resolved by name;
- internal fixed-width record structures must still remain internally coherent;
- PRX native tables are different: their pointers/addresses require relocation-aware patching.

---

## 3. Logical `CardDatabaseRoot`

The loader populates a structure with at least the following proven offsets:

```c
typedef struct CardDatabaseRoot {
    void *unknown_00;          // +0x00

    void *card_name;           // +0x04  CARD_Name_LANG.bin
    void *unknown_08;          // +0x08
    void *card_index;          // +0x0C  CARD_Indx_LANG.bin
    void *unknown_10;          // +0x10
    void *card_desc;           // +0x14  CARD_Desc_LANG.bin

    uint16_t *card_sort;       // +0x18  CARD_Sort_LANG.bin
    uint32_t *dlg_index;       // +0x1C  DLG_Indx_LANG.bin
    void     *dlg_text;        // +0x20  DLG_Text_LANG.bin

    uint8_t  *card_genre;      // +0x24  CARD_Genre.bin
    void     *card_top;        // +0x28  CARD_Top_LANG.bin
    void     *card_samepict;   // +0x2C  CARD_SamePict_LANG.bin

    uint8_t  *card_prop;       // +0x30  CARD_Prop.bin
    uint32_t *card_pass;       // +0x34  CARD_Pass.bin
    uint16_t *card_intid;      // +0x38  CARD_IntID.bin
} CardDatabaseRoot;
```

The three `unknown_*` fields are intentionally left unnamed.

---

## 4. Card IDs and internal IDs

### 4.1 External range

`CARD_IntID.bin` contains:

```text
2,958 × uint16
```

and maps the range:

```text
4000..6957 inclusive
```

EBOOT `0x4743C` implements the core lookup:

```c
uint16_t card_id_to_internal(uint16_t card_id)
{
    if (card_id < 4000)
        return 0;

    return CARD_IntID[card_id - 4000];
}
```

The function itself does not perform an upper-bound check; other loops commonly use `6958` as the exclusive maximum.

### 4.2 Population

```text
possible external IDs in existing range : 2,958
occupied external IDs                   : 2,479
unused IDs                              :   479
active internal records                 : 2,479
internal record 0                       : sentinel
active internal range                   : 1..2479
```

### 4.3 Modding consequence

For a first implementation, prefer an **unused external ID inside `4000..6957`**. This avoids auditing and patching the many hardcoded maximum-ID constants required to enlarge the external namespace.

The proven static proof-of-concept used ID `4661`, an unused ID already inside the existing artwork/card-ID ranges.

---

## 5. `CARD_Prop.bin`

`CARD_Prop.bin` is:

```text
19,840 bytes
2,480 records
8 bytes / record
```

including internal record zero.

```c
typedef struct CardPropRaw {
    uint32_t prop1;
    uint32_t prop2;
} CardPropRaw;
```

### 5.1 `prop1`

```text
bits  0..12 : external Card ID
bits 13..21 : ATK / 10 raw
bits 22..30 : DEF / 10 raw
bit      31 : active/present record
```

```c
card_id = prop1 & 0x1FFF;
atk_raw = (prop1 >> 13) & 0x1FF;
def_raw = (prop1 >> 22) & 0x1FF;
active  = (prop1 >> 31) & 1;
```

All 2,479 active records have the active bit set.

`atk_raw == 0x1FF` and `def_raw == 0x1FF` are special values used for non-numeric/dynamic `?`-style statistics.

The engine has different accessors for math-oriented usage and UI-preserving usage; one family can normalize the special value while another preserves an unknown/sentinel representation.

### 5.2 `prop2`

```text
bits  0..3  : kind
bits  4..7  : attribute
bits  8..11 : level
bits 12..14 : icon
bits 15..19 : monster/card type
bits 20..22 : rarity raw
bits 23..31 : zero in all active TF1 records observed
```

```c
kind      =  prop2        & 0x0F;
attribute = (prop2 >> 4)  & 0x0F;
level     = (prop2 >> 8)  & 0x0F;
icon      = (prop2 >> 12) & 0x07;
type      = (prop2 >> 15) & 0x1F;
rarity    = (prop2 >> 20) & 0x07;
```

---

## 6. `kind` enum

| Value | Meaning | Active TF1 cards |
|---:|---|---:|
| `0` | Normal Monster | 597 |
| `1` | Effect Monster | 829 |
| `2` | Fusion Monster (non-effect) | 54 |
| `3` | Fusion Effect Monster | 51 |
| `4` | Ritual Monster (non-effect) | 15 |
| `5` | Ritual Effect Monster | 11 |
| `6` | Toon | 9 |
| `7` | Spirit | 12 |
| `8` | Union | 15 |
| `9` | Token | 28 |
| `10` | Unused in active TF1 cards | 0 |
| `11` | Unused in active TF1 cards | 0 |
| `12` | Unused in active TF1 cards | 0 |
| `13` | Spell | 506 |
| `14` | Trap | 352 |
| `15` | Unused in active TF1 cards | 0 |

The EBOOT also exposes a **coarser card class** used by rule code. The observed normalization is:

```text
Normal / Token                   -> class 0
Effect / Toon / Spirit / Union   -> class 1
Ritual                           -> class 2
Fusion                           -> class 3
Spell                            -> class 7
Trap                             -> class 8
```

This class abstraction is important in Phase 2, especially for summon legality and revival logic.

---

## 7. Attribute enum

| Value | Meaning | Active TF1 cards |
|---:|---|---:|
| `0` | None / dynamic (observed on dynamic Tokens) | 3 |
| `1` | LIGHT | 246 |
| `2` | DARK | 441 |
| `3` | WATER | 182 |
| `4` | FIRE | 100 |
| `5` | EARTH | 500 |
| `6` | WIND | 149 |
| `7` | DIVINE (label exists; no active TF1 card observed) | 0 |
| `8` | Spell sentinel | 506 |
| `9` | Trap sentinel | 352 |

The three active records with attribute `0` are dynamic Tokens; they also have type `0`.

---

## 8. Monster/card Type enum

| Value | Meaning | Active TF1 cards |
|---:|---|---:|
| `0` | None / dynamic | 3 |
| `1` | Dragon | 82 |
| `2` | Zombie | 70 |
| `3` | Fiend | 181 |
| `4` | Pyro | 43 |
| `5` | Sea Serpent | 12 |
| `6` | Rock | 67 |
| `7` | Machine | 159 |
| `8` | Fish | 28 |
| `9` | Dinosaur | 31 |
| `10` | Insect | 77 |
| `11` | Beast | 106 |
| `12` | Beast-Warrior | 43 |
| `13` | Plant | 42 |
| `14` | Aqua | 94 |
| `15` | Warrior | 228 |
| `16` | Winged Beast | 49 |
| `17` | Fairy | 90 |
| `18` | Spellcaster | 157 |
| `19` | Thunder | 26 |
| `20` | Reptile | 33 |
| `21` | Divine-Beast (label exists; no active TF1 card observed) | 0 |
| `22` | Spell | 506 |
| `23` | Trap | 352 |
| `24` | Ticket (EBOOT label exists; no active TF1 card observed) | 0 |

The important Phase-2 observation is that small Type values are also reused by the standard Fusion recipe system as **generic material selectors**.

---

## 9. Spell/Trap `icon` enum

| Value | Meaning | Active TF1 cards |
|---:|---|---:|
| `0` | Normal / none | 2,077 |
| `1` | Counter | 26 |
| `2` | Field | 30 |
| `3` | Equip | 94 |
| `4` | Continuous | 175 |
| `5` | Quick-Play | 50 |
| `6` | Ritual | 27 |
| `7` | Unused | 0 |

`icon` is **gameplay metadata**, not just a graphical icon. Core code branches on it for Quick-Play timing, Counter response behavior, persistent Field/Equip/Continuous lifecycle, and Ritual handling.

---

## 10. Rarity

Observed values:

| Raw rarity | Active TF1 cards |
|---:|---:|
| `0` | 1,513 |
| `1` | 510 |
| `2` | 0 |
| `3` | 300 |
| `4` | 156 |
| `5` | 0 |
| `6` | 0 |
| `7` | 0 |

Only `0`, `1`, `3`, and `4` occur in the active database.

The field is structurally verified. Its exact original tier names are not required for card-play correctness and are not assigned here without stronger source evidence.

Cross-module usage strongly separates it from duel rules: `libshop` consumes the rarity accessor; `libduel_eng` does not use it as a gameplay property in the observed call graph.

---

## 11. `CARD_Genre.bin`

### 11.1 Physical format

```text
14,880 bytes
2,480 records
6 bytes / record
48 storage bits / card
```

```c
typedef struct CardGenreRaw {
    uint16_t word0;
    uint16_t word1;
    uint16_t word2;
} CardGenreRaw;
```

EBOOT `0x479EC` behaves as:

```c
bool card_has_genre(CardId id, unsigned bit)
{
    internal = card_id_to_internal(id);
    rec = CARD_Genre + internal * 6;
    return (rec->word[bit / 16] >> (bit % 16)) & 1;
}
```

Therefore the 48 positions are explicitly treated as individual flags.

### 11.2 Canonical UI labels

EBOOT `0x47940` maps Genre index `0..35` to DLG entries `701..736`. The names below are therefore the **game's own labels**, not inferred names.

| Index | English label | Italian label | Storage | Cards with stored bit |
|---:|---|---|---|---:|
| `0` | New Card | Nuova Carta | synthetic/UI | 0 stored |
| `1` | Remove card from play | Rimuovi Carte dal gioco | persistent bit | 95 |
| `2` | Destroy Spell/Trap | Distruggi Magia/Trappola | persistent bit | 131 |
| `3` | Destroy monster | Distruggi il Mostro | persistent bit | 209 |
| `4` | Deck destruction | Distruzione del Deck | persistent bit | 41 |
| `5` | Hand destruction | Distruzione della Mano | persistent bit | 59 |
| `6` | LV Monsters | LV dei Mostri | persistent bit | 26 |
| `7` | Toon | Toon | persistent bit | 12 |
| `8` | Spirit | Spirit | persistent bit | 16 |
| `9` | Union | Union | persistent bit | 29 |
| `10` | Fusion Material | Materiale da Fusione | persistent bit | 162 |
| `11` | Token | Segna | persistent bit | 56 |
| `12` | Flip Effect | Effetto da Scoperta | persistent bit | 93 |
| `13` | Change card position | Cambia la posizione Carte | persistent bit | 93 |
| `14` | Get control | Usa i controlli | persistent bit | 31 |
| `15` | Cancel out Effect | Annulla Effetto | persistent bit | 97 |
| `16` | Attribute | Attributo | persistent bit | 119 |
| `17` | Type | Tipo | persistent bit | 212 |
| `18` | Return card | Fai tornare la Carta | persistent bit | 49 |
| `19` | Increase draw | Aumenta estrazione | persistent bit | 72 |
| `20` | Search Deck | Cerca nel Deck | persistent bit | 150 |
| `21` | Recover cards from Graveyard | Recupera Carte dal Cimitero | persistent bit | 157 |
| `22` | Increase/Decrease ATK/DEF | Aumenta/Riduci ATK/DEF | persistent bit | 331 |
| `23` | Pierce | Perfora | persistent bit | 33 |
| `24` | Cannot be destroyed | Non si può distruggere | persistent bit | 54 |
| `25` | Restrict Attack | Limita attacco | persistent bit | 103 |
| `26` | Direct Attack | Attacco Diretto | persistent bit | 42 |
| `27` | Multiple Attack | Attacco Multiplo | persistent bit | 30 |
| `28` | Reduce Life Points | Riduci Life Points | persistent bit | 166 |
| `29` | Recover Life Points | Recupera Life Points | persistent bit | 65 |
| `30` | Spell Counter | Segnalino Magia | persistent bit | 19 |
| `31` | Gamble | Gioca | persistent bit | 38 |
| `32` | Special Summon | Evocazione Speciale | persistent bit | 311 |
| `33` | Cannot perform Normal Summon | Non puoi eseguire Evoc. Norm. | persistent bit | 200 |
| `34` | Game Original | Originale di questa partita | persistent bit | 20 |
| `35` | Card with a different artwork | Carta con disegni diversi | synthetic/UI | 0 stored |

### 11.3 Persistent vs synthetic categories

The actual persistent per-card bits used in vanilla are:

```text
1..34
```

Two search categories are synthesized:

- index `0`, `New Card`: bit 0 is zero for every static card and depends on external/runtime UI state;
- index `35`, `Card with a different artwork`: bit 35 is zero for every card and is derived from `CARD_SamePict`.

Bits `36..47` are zero in the vanilla database.

### 11.4 Important correction: Genre is not proven as rule enforcement

Genre index 33 is canonically labeled:

```text
Cannot perform Normal Summon
Non puoi eseguire Evoc. Norm.
```

This describes the card category correctly.

However, the observed **duel enforcement** of Normal Summon/Set restrictions in Phase 2 does not read Genre bit 33. It uses EBOOT rule/classifier functions and Card-ID-specific classification.

Observed consumers of the Genre API are strongly associated with:

```text
deck filtering
card selection/filter UI
catalog/search categories
```

Therefore the safe model is:

```text
CARD_Genre = semantic/search metadata
```

not:

```text
CARD_Genre = universal source of gameplay rules
```

A new card should still set Genre consistently for UI/search behavior, but the patcher must separately implement any native gameplay restriction.

---

## 12. Localized card text

### 12.1 `CARD_Indx_LANG.bin`

Italian size:

```text
19,848 bytes
```

The table contains `2,480 + 1` entries, each:

```c
struct CardTextIndex {
    uint32_t name_offset;
    uint32_t description_offset;
};
```

The final extra entry is a terminal end-offset pair matching the lengths of the name and description streams.

### 12.2 `CARD_Name_LANG.bin` / `CARD_Desc_LANG.bin`

Strings are UTF-16LE, NUL-terminated.

A new internal record therefore requires:

1. appending the name and description strings;
2. appending a new index entry for the record;
3. preserving a correct terminal index entry.

---

## 13. `CARD_Pass.bin`

```text
9,920 bytes
2,480 × uint32
```

It stores the printed card password.

The EBOOT also contains reverse lookup logic from password to card.

This table must be extended when adding an internal card record.

---

## 14. `CARD_Sort_LANG.bin`

```text
4,960 bytes
2,480 × uint16
```

For the 2,479 active cards, the nonzero values form a permutation of `1..2479`, representing localized alphabetical order.

This is a UI/indexing table, not a duel-rule table.

When adding cards, a robust patcher should rebuild the localized order rather than blindly copying a donor sort value.

---

## 15. `CARD_Top_LANG.bin`

Italian size:

```text
110 bytes
```

Format:

```c
uint16_t count;

struct CardTopEntry {
    uint16_t character;
    uint16_t first_card_id_or_index;
} entries[count];
```

For western languages, the observed count is 27 (`*` plus `A..Z`). Japanese uses a different kana-oriented bucket set.

It is an acceleration/index structure for localized card browsing.

---

## 16. `CARD_SamePict_LANG.bin`

Italian size:

```text
150 bytes
```

Format:

```c
uint16_t count; // 37 in vanilla

struct SamePictureEntry {
    uint16_t internal_id;
    uint16_t extra_picture_count;
} entries[count];
```

The accessor returns:

```text
1 + extra_picture_count
```

for listed cards and `1` otherwise.

This table drives alternate-artwork behavior and synthetic Genre category 35.

---

## 17. DLG resources

```text
DLG_Indx_I.bin : 2,948 bytes = 737 uint32 offsets
DLG_Text_I.bin : 56,692 bytes UTF-16LE text
```

These are generic UI/prompt messages used by duel and other subsystems, not per-card effect text.

They are especially useful in Phase 2 as anchors for generic Normal/Flip/Special/Set and Ritual/Fusion prompts.

---

## 18. Cross-language separation

Across the six supplied localized databases, these tables are byte-identical:

```text
CARD_Prop.bin
CARD_Genre.bin
CARD_IntID.bin
CARD_Pass.bin
CARD_SamePict_LANG.bin content
```

Localized tables differ as expected:

```text
CARD_Name_LANG
CARD_Desc_LANG
CARD_Indx_LANG
CARD_Sort_LANG
CARD_Top_LANG
DLG_Indx_LANG
DLG_Text_LANG
```

This strongly separates **global card/rule metadata** from localization and presentation.

---

## 19. Artwork packages

Card artwork is independent from `cardinfo_*.ehp`.

The proven Italian packages are:

```text
cardh_i.cip  high-resolution artwork
cardm_i.cip  medium-resolution artwork
```

Both use a direct Card-ID index:

```text
minimum Card ID : 4007
maximum Card ID : 6957
index offset    : 0x30
entry size      : 8 bytes
```

```c
entry = package + 0x30 + (card_id - 4007) * 8;
```

The exact semantic names of the two `uint32_t` entry words are not required for aliasing and remain intentionally unnamed.

The database and both artwork packages contain the same set of 2,479 active card IDs.

### Modding consequence

For new IDs inside `4007..6957`, artwork can be introduced by creating/patching the appropriate index entry and image payload, or initially aliased to an existing donor as demonstrated by the static proof.

IDs `4000..4006` are inside the database range but outside the simple artwork index range and are therefore inconvenient first choices.

---

## 20. Phase-1 patching contract

For a new card using an unused external ID in the existing range:

```text
1. choose unused Card ID
2. allocate next internal ID
3. set CARD_IntID[new_id - 4000] = new_internal
4. append CARD_Prop record with property Card ID rewritten
5. append CARD_Pass
6. append CARD_Genre
7. rebuild/extend localized name/description/index
8. rebuild localized sort/top structures as needed
9. add/update CARD_SamePict only if multiple artwork variants exist
10. add or alias artwork index/data
11. configure Phase-2 play/summon behavior
12. configure Phase-3 native effect registrations when the card has effects
```

The old static proof demonstrated that the internal tables can be extended coherently while preserving terminal text offsets.

---

# Part II — Phase 2: Play and summon subsystem

## 21. Phase-2 architectural conclusion

The research supports a **generic play/summon framework** in the sense relevant to modding: reusable action providers, classifiers, candidate enumerators, procedure coroutines, placement state machines and event machinery.

It is not necessary—and is not currently demonstrated—that there is a single monolithic original function named `SummonEngine`.

A better model is:

```text
static card data
      |
      v
action providers
      |
      +--> Normal Summon / Monster Set
      +--> self Special Summon
      +--> Spell/Trap Activate
      +--> Spell/Trap Set
      |
      v
action dispatcher
      |
      +--> generic procedure / timing rules
      |
      v
common runtime context
      |
      v
physical placement / state transition
      |
      v
Normal / Flip / Special / Set events
```

The most card-specific part of this architecture is often the **dispatch/classification layer**, while lower-level mechanics are shared.

---

## 22. Action-mask and generic action-code contract

The card/action UI uses a bit mask whose set-bit index is the generic action code. The deeper Phase-2 pass expands the previously known subset into the following operational map:

| Action mask bit | Action code | Operational meaning | Confidence / note |
|---:|---:|---|---|
| `0x001` | `0` | Attack | **Very high**; attack availability is produced by battle/target gates, while the generic executor's code-0 branch is a no-op because attack execution belongs to the battle state machine |
| `0x002` | `1` | internal selection/resource interaction | **Open semantic name**; execution enters selection/list infrastructure and the Card-ID rule registry rather than an ordinary play/summon action |
| `0x004` | `2` | self Special Summon from hand | **Verified / very high** |
| `0x008` | `3` | Activate Spell/Trap/effect action | **Verified / very high** |
| `0x010` | `4` | Normal Summon | **Verified / very high** |
| `0x020` | `5` | Flip Summon | **Very high**; the executor converges on the summon continuation carrying event/type `0x20`, independently identified as Flip Summon |
| `0x040` | `6` | Monster Set | **Verified / very high** |
| `0x080` | `7` | Spell/Trap Set | **Verified / very high** |
| `0x100` | `8` | Change Battle Position, variant A | **Verified family; direction open** |
| `0x200` | `9` | Change Battle Position, variant B | **Verified family; direction open** |
| `0x400` | `10` | Surrender | **Verified / very high**; the executor enforces the turn threshold and uses DLG 82, the localized surrender warning |

The dispatcher around `libduel_eng:0x48B68` consumes action codes `0..10`.

The important architectural correction is that this dispatcher is **not the sole owner of every action**. In particular, action code `0` (Attack) does not have a normal executor branch because the actual attack flow belongs to the battle state machine. Consequently, a no-op/default branch in `0x48B68` must not be interpreted as “unused action code”.

### 22.1 Attack (`0x001`, code `0`)

The provider/gate family around `0xE4994` / `0xE4E0C` is centered on attack legality and target availability. Its hardcoded exceptional-card set includes multiple-attack/special-attack families such as Hayabusa Knight, Mataza, Twin-Headed Beast, Cyber Twin Dragon, Ben Kei and Asura Priest.

Operational contract:

```text
0x001 available
    -> Attack is selectable
    -> battle state machine owns attacker/target selection and execution
```

### 22.2 Internal action code `1`

The code-1 path enters `0x470F0`, which builds/consumes selection buffers and uses the Card-ID candidate/resource registry (`0xB8B58`, wrappers `0xB8BC8/0xB8C28`). It does not currently justify a public gameplay label comparable to Summon, Set or Activate.

For tool design, keep it internal until a canonical purpose is proven:

```c
ACTION_INTERNAL_SELECT_RESOURCE = 1; // reverse-engineering operational label
```

### 22.3 Flip Summon (`0x020`, code `5`)

The code-5 path converges through the Flip Summon continuation and establishes summon event/type `0x20`. This closes the previously partial Flip-Summon action contract.

### 22.4 Battle-position changes (`0x100/0x200`, codes `8/9`)

Both variants converge on the same execution family and ultimately the duel command already normalized as:

```text
CMD 0x34 = CHANGE_BATTLE_POSITION
```

The availability provider distinguishes two live-monster state values and exposes either `0x100` or `0x200`. The **family** is therefore verified, while the exact direction mapping (for example attack-to-defense versus defense-to-attack) remains open until the 2-bit position/state enum is normalized independently.

### 22.5 Surrender (`0x400`, code `10`)

The code-10 executor checks the turn threshold and, when surrender is not yet legal, invokes DLG entry `82`:

```text
Puoi arrenderti dall'inizio del 10° turno.
```

This gives an independent localized-text anchor for the action.

---

## 23. Normal Summon / Monster Set

### 23.1 Generic provider

`libduel_eng:0x235E8` is the main observed provider for standard Normal Summon/Set availability.

It applies generic conditions and calls EBOOT rule functions rather than requiring a per-card summon callback.

### 23.2 Why Mystical Elf works with zero native effect registrations

Mystical Elf is a Normal Monster and has no main or secondary effect registrations.

It can still be Normal Summoned or Set because those operations are supplied by the generic core.

This is an important modding proof:

> A new ordinary monster does not need a custom “summon function”.

### 23.3 Normal-Summon restriction enforcement

The relevant EBOOT chain is:

```text
EBOOT 0x49A18
    -> EBOOT 0x499B4
        -> EBOOT 0x49640 for special/card-ID classification
```

The code distinguishes generic card classes and a hardcoded/classified set of monsters with exceptional summon rules.

Fusion and Ritual classes are rejected from the ordinary Normal Summon/Set path. Effect-family monsters may be checked against the special classifier.

This is the observed **gameplay enforcement** path and is separate from `CARD_Genre` bit 33.

### 23.4 Aqua Spirit example

Aqua Spirit (`Card ID 5253 / 0x1485`) is explicitly recognized in the special classifier and is therefore excluded from standard Normal Summon/Set.

This is why the menu behavior differs from Mystical Elf even though both are Level 4 monsters.

---

## 24. Self Special Summon provider

`libduel_eng:0x23F90` is the observed provider for a card's own Special Summon procedure from the hand.

Its relevant result is:

```text
0x04 = self Special Summon action available
```

It performs Card-ID/procedure dispatch and shared availability checks.

### 24.1 Separation from the effect tables

Aqua Spirit has no secondary summon registration and its main effect record is associated with its separate standby-position effect. Therefore its own summon procedure is not implemented by the normal five effect slots.

Other self-Special monsters with no relevant main/secondary effect package reinforce the same conclusion.

---

## 25. Candidate/resource registry

A sorted registry starts at:

```text
libduel_eng VA 0x10B018
```

Lookup:

```text
0xB8B58
```

wrappers:

```text
0xB8BC8
0xB8C28
```

The table is best described broadly as:

```c
typedef struct CardRuleCallbackEntry {
    uint32_t card_id;
    void *candidate_or_resource_callback;
} CardRuleCallbackEntry;
```

It should **not** be named exclusively “summon material table”: Polymerization and other systems also use the same lookup family.

### 25.1 Elemental self-Special family

Aqua Spirit, Spirit of Flames, The Rock Spirit, Garuda and related cards reuse callback:

```text
0xAF634
```

The callback is parameterized by the Attribute of the card being summoned, allowing a single rule to enumerate FIRE/WATER/EARTH/WIND candidates as appropriate.

### 25.2 Modding consequence

For a custom card using an already supported procedure family, a new custom material-selection implementation may not be needed. A new `Card ID -> existing callback` entry plus the necessary dispatcher/classifier wiring may be sufficient.

For a genuinely new predicate, only a small callback may need to be added while retaining the generic selection and summon continuation.

---

## 26. Self-Special execution

Availability and execution are separate.

When the player actually selects self Special Summon, a Card-ID/procedure dispatcher around:

```text
0x2AD94
```

selects a reusable procedure coroutine.

The Aqua/Chaos-related family reaches a large coroutine around:

```text
0x28BC8
```

which performs procedure work such as:

```text
candidate construction
selection UI
waiting/yielding
selected-resource processing
material/cost consumption
procedure completion
```

The important architecture is:

```text
procedure code handles "how to satisfy the summon condition"
generic continuation handles "how to put the monster into play"
```

---

## 27. Common summon context and placement

After a valid procedure, multiple summon sources converge on common runtime-context initializers, including the family around:

```text
0x2161C
0x219D8
0x21BE4 / 0x21BF0
```

The exact full struct layout is not yet given a final C ABI, but it contains the expected information:

```text
player/controller
Card ID
source/runtime identity
chosen Monster Zone
mode/state flags
summon-history information
```

Normal Summon/Set paths also build the same family of global/context state, supporting the conclusion that they converge on common lower-level machinery.

---

## 28. Physical Monster Zone instantiation

A major correction from earlier command-catalog work:

```text
CMD 0x4F
```

has a producer in the core and is part of the physical placement/instantiation path.

Handler:

```text
0xD6E50
    -> 0xDE6CC
```

The lower helper:

1. computes a 20-byte live Monster Zone record;
2. clears/initializes the destination;
3. copies the source card descriptor;
4. allocates/updates runtime serial identity;
5. initializes per-card runtime fields/flags;
6. updates player/field structures.

Therefore the safe label is:

```text
CMD 0x4F = instantiate/place live card in monster-zone runtime state
```

not a card-specific summon function.

The source abstraction is generic enough that it should not be reduced to only “Hand -> Field”.

---

## 29. Summon events

Generic duel events are separately represented for:

```text
0x1F = Normal Summon
0x20 = Flip Summon
0x21 = Special Summon
0x09 = Set
```

The mapping is anchored by the game's generic DLG messages and the corresponding duel-manager/duel-engine dispatcher paths.

This further separates:

```text
physical card placement
```

from:

```text
announce/process a successful summon type
```

---

## 30. Proper-summon / revival-history contract

This was one of the most important Phase-2 questions for adding summon-restricted custom monsters.

### 30.1 Persistent descriptor

Cards preserved outside the live Monster Zone use a packed descriptor whose low bits contain the Card ID:

```text
bits 0..12 : Card ID
bit  14    : 0x4000 history marker
bit  15    : additional runtime metadata
```

### 30.2 Revival legality

The generic Monster Reborn target legality path around:

```text
0xE9A88
```

combines:

- static class/card restrictions;
- card-specific exceptions;
- runtime metadata of the particular graveyard instance.

For relevant Fusion/Ritual/summon-restricted cards, the `0x4000` marker participates in determining whether the instance may be revived.

### 30.3 Write path

The common valid-summon initializer receives a boolean/state that propagates into the context and then becomes descriptor bit `0x4000`.

Valid self-Special procedures, standard Fusion and standard Ritual paths return through the continuation that establishes this history.

### 30.4 Operational name

For modding, use:

```c
#define CARD_HISTORY_REVIVAL_ELIGIBLE 0x4000
```

This is an **operational contract**, not a claim about the original Konami symbol name.

### 30.5 Practical consequence

A custom “must first be Special Summoned...” monster should reuse the normal **valid self-Special continuation** after its procedure succeeds. The core can then establish/preserve the same revival-history marker rather than requiring the modder to duplicate revival bookkeeping manually.

---

## 31. Spell/Trap play framework

Spell/Trap behavior mirrors the monster action architecture:

```text
Spell/Trap in hand/field
      |
      +--> Activate provider -> 0x08 -> action code 3 -> effect lifecycle
      |
      +--> Set provider      -> 0x80 -> action code 7 -> generic S/T placement
```

---

## 32. Spell/Trap Set

Action:

```text
mask 0x80
action code 7
```

Path:

```text
0x48B68 dispatcher
    -> 0x2FCB8
        -> 0xC0260
            -> CMD 0x50
                -> 0xD7260
```

### Important correction

`CMD 0x50` was initially inferred as Dust-Tornado-specific because Dust Tornado uses it.

That interpretation is superseded.

The normal Spell/Trap Set action also uses this family. Dust Tornado is reusing the **generic Spell/Trap Set/placement primitive**.

Therefore a new ordinary Spell or Trap does not need a custom function merely to be Set.

---

## 33. Spell/Trap activation

The observed hand adapter around `0x659F4` constructs an effect context and enters generic activation legality around `0x644DC`.

A field-source adapter around `0x64150` converges on the same generic legality path.

The generic checker applies timing/type/runtime restrictions before entering the per-card main effect lookup.

Activation then reaches the established wrapper:

```text
0x49520
```

which implements:

```text
slot2 activation/feasibility
      |
      +-- return 0      -> reject
      +-- return >= 2   -> accept without normal slot1 candidate scan
      +-- return 1      -> if slot1 exists, scan candidates
```

### 33.1 Action execution

`ACTION_ACTIVATE = 0x08` becomes:

```text
action code 3
```

through `0x48B68`.

Manual activation and secondary/event registration can converge on this same action code, after which the engine enters the normal native effect lifecycle.

---

## 34. Spell/Trap subtype rules supplied by core

Because `CARD_Prop.icon` is consumed by the engine, the following behavior is substantially generic:

### Counter Trap (`icon=1`)

Recognized by response/chain machinery as a distinct timing class. The exact internal Spell-Speed enum is not fully named here, but Counter is not cosmetic metadata.

### Field Spell (`icon=2`)

Recognized by persistent/field lifecycle code.

### Equip Spell (`icon=3`)

Recognized as persistent and interacts with generic card-relation/equip machinery.

### Continuous Spell/Trap (`icon=4`)

Recognized as persistent.

### Quick-Play Spell (`icon=5`)

Has dedicated activation/timing handling, including set-turn restrictions.

### Ritual Spell (`icon=6`)

Recognized by the Ritual subsystem and standard Ritual effect package.

---

## 35. Set-turn restrictions

The generic activation checker contains the normal rule preventing newly Set Traps/Quick-Play Spells from being activated immediately, with native exceptions for special rules/cards such as Temple of the Kings, Makyura and Jetroid-related paths.

Therefore a new ordinary Trap does **not** need to implement the “cannot activate on the turn it was Set” rule itself.

---

## 36. Spell/Trap post-resolution persistence

A classifier around:

```text
0x4A6AC
```

distinguishes sources that remain persistent after effect resolution.

Generic persistent subtypes include:

```text
Field
Equip
Continuous
```

The classifier also includes card-specific exceptions for Normal-icon cards whose special behavior keeps them on the field.

For nonpersistent sources, the post-resolution manager marks them for standard cleanup; the final physical move-to-Graveyard is distributed through later chain/sweep machinery and has not been reduced to one final named primitive.

### Modding conclusion

The exact last cleanup instruction is not required for a first patcher. If a new card uses the standard subtype/lifecycle, the core performs the normal post-resolution cleanup/persistence decision.

---

## 37. Main effect-context categories and native lifecycle

The four main `CardEffectEntry` arrays are **not card-type tables**. They are selected from a packed runtime effect/card descriptor. The lookup at `libduel_eng:0x48D74` extracts a 2-bit category from the context and then performs the binary search by Card ID.

This is a critical architectural result: the same card can legitimately have main records in multiple groups because the engine can present the same Card ID under different **effect runtime contexts**.

### 37.1 Operational main-group model

The following names are reverse-engineering operational labels, not original Konami symbols:

| Group | Proven / strongly supported use | Recommended operational label | Confidence |
|---:|---|---|---|
| `0` | normal/default activation legality; overwhelmingly used by ordinary Spell/Trap activation | `MAIN_CTX_DEFAULT_ACTIVATION` | **Strong / very high** |
| `1` | field-state-triggered processing; almost every card marked by the game as `Flip Effect` has a group-1 record, and Flip/position-change flows force this category | `MAIN_CTX_FIELD_STATE_TRIGGER` | **Strong / very high** |
| `2` | special/off-field source context; monster effects activated from the hand are explicitly routed here | `MAIN_CTX_SPECIAL_OR_OFFFIELD` | **Verified for hand-monster activation; broader group meaning still open** |
| `3` | face-up field/manual-effect availability path; includes representative manually activated monster effects | `MAIN_CTX_FACEUP_FIELD_MANUAL` | **Strong / very high** |

Do **not** reduce these to `Monster / Spell / Trap / ...`: sampling disproves that model, and code paths can modify the category of the same runtime descriptor before lookup.

### 37.2 Strong group-1 / Flip correlation

`CARD_Genre` index 12 is the game's own `Flip Effect` category. In the supplied TF1 EU database, 92 of the 93 cards carrying this marker have a main registration in group 1. Most are group-1-only, while a minority also participate in group 2 or 3.

This does not prove that group 1 means only “Flip Effect”; instead it demonstrates that group 1 is a central field-state-trigger surface whose most visible family is Flip effects.

### 37.3 Proven hand-monster use of group 2

The hand-source activation path checks the card's coarse monster family and a Card-ID/special-effect classifier before forcing main category `2`. The hardcoded family includes representative hand-activated monster effects such as Kuriboh, Thunder Dragon, Gravekeeper's Watcher, King of the Swamp and Herald-family cards.

Therefore the following statement is safe:

> **Monster effects activated from the hand use main group 2.**

It is **not** yet safe to rename the entire group `HAND_EFFECT`, because other trigger/off-field families also appear in it.

### 37.4 Five-slot lifecycle, refined

The established main record remains:

```c
typedef struct CardEffectEntry {
    uint32_t card_id;
    void *slot0;
    void *slot1;
    void *slot2;
    void *slot3;
    void *slot4;
} CardEffectEntry; // 24 bytes
```

The lifecycle contract can now be stated more precisely:

```text
select main context group
        |
        v
binary-search Card ID
        |
        v
slot2 : activation / feasibility
        |
        +--> optional slot1 candidate/target scan
        |
        v
slot3 : lifecycle stage A
        |
        +--> success/result persisted in runtime effect context
        |
        v
slot4 : lifecycle stage B
        |
        +--> success/result persisted in runtime effect context
        |
        v
slot0 : operation / resolution coroutine
```

`slot3` and `slot4` therefore must no longer be described merely as generic boolean checks. Their exact gameplay names remain open, but successful execution is persisted in distinct context flag bits before the operation stage. `slot0` behaves as a state-machine/coroutine callback: in the central lifecycle, a nonzero result can keep the operation pending while zero completes the stage.

For an effect SDK, expose the **sequencing contract** now, but do not invent semantic names such as `pay_cost` or `select_target` for slot3/slot4 until independently proven across representative card families.

---

## 38. Secondary registration/event surfaces

The eight secondary groups are not alternate `slot0` tables. They are **registration/eligibility surfaces** scanned by engine state machines. Their handlers are commonly invoked on a constructed runtime card/effect context; a successful result can enqueue normal action code `3` (Activate), after which execution converges on the ordinary main-effect lifecycle.

Generic operational flow:

```text
SecondaryRegistration { card_id, handler }
        |
        v
engine scans relevant runtime cards / locations
        |
        v
build EffectContext
        |
        v
common legality / context adaptation
        |
        v
handler(ctx, arg)
        |
        +--> 0 : unavailable, scan continues
        |
        +--> nonzero : registration/window succeeds
                         |
                         v
                    enqueue action 3
                         |
                         v
                    main effect lifecycle
```

This is why a secondary handler must not be treated as the card's resolution callback.

### 38.1 Operational classification of the eight groups

The exact original event names are not fully recovered. The caller/state-machine analysis supports the following conservative model:

| Secondary group | Operational role | Confidence / limit |
|---:|---|---|
| `g0` | generic response / chain-window provider | **Strong**; broad reactive surface |
| `g1` | response/chain surface with strong Counter/negation concentration | **Strong**; do not overname as a specific Spell-Speed enum yet |
| `g2` | turn/phase state-machine hook | **Structural high**, exact canonical phase open |
| `g3` | phase/action availability hook | **Structural high**, exact canonical phase open |
| `g4` | battle-timing core hook | **Strong** |
| `g5` | secondary/extended battle-timing hook | **Strong** |
| `g6` | general effect provider reused in multiple contexts, including a monster-filtered scan variant | **Strong**; explicitly not a universal summon group |
| `g7` | late-turn/phase-maintenance hook | **Strong**, exact canonical phase open |

### 38.2 Chain/response surfaces (`g0/g1`)

`g0/g1` are scanned inside chain/response state-machine paths that alternate player response opportunities. `g1` is especially enriched for Counter Trap / negation families. The evidence supports **response/chain** naming at the operational level, but not a hard assignment to a specific modern Spell-Speed number without a separate speed-enum proof.

### 38.3 Battle timing (`g4/g5`)

The `g4/g5` scanner pair is called from attack/battle processing. The two groups are small and contain cards whose activation timing is battle-related. The safe label is therefore **battle timing**. `Damage Step` is intentionally not claimed until the precise battle substate is anchored independently.

### 38.4 General provider (`g6`)

Two scan paths exist for `g6`: one applies a monster-family filter before scanning, while another scans the group more generally. The group itself contains mixed card kinds, so it cannot be named as a summon-only or monster-only registration surface.

### 38.5 Phase hooks (`g2/g3/g7`)

These groups are reached from the main turn/phase state machine through function-pointer/state dispatch. Their placement proves that they are not all equivalent chain windows. The exact mapping to `Draw / Standby / Main1 / Battle / Main2 / End` remains deliberately open pending an independent phase-state anchor.

### 38.6 Multi-effect consequence

A card with several textual or timing-dependent effects may require a combination of:

```text
one or more main-group records
+ multiple main slots inside each record
+ zero or more secondary registrations
+ ordered duplicate rows inside a secondary group
```

Therefore the PSP Modding Studio abstraction should treat a native effect as an **effect package**, not as a single callback pointer.

---

## 39. Standard Fusion recipe system

### 39.1 Table

Base:

```text
libduel_eng:0x10ACB4
```

Vanilla:

```text
94 records × 8 bytes
```

```c
typedef struct FusionRecipe {
    uint16_t fusion_monster_id;
    uint16_t material_1;
    uint16_t material_2;
    uint16_t material_3;
} FusionRecipe;
```

### 39.2 Material specification

Validator behavior:

```c
if (material_spec == 0) {
    // unused material slot
} else if (material_spec < 21) {
    // generic Monster Type selector
} else {
    // specific/exact card-material path
}
```

Examples established by the vanilla table include:

```text
Dark Paladin
  Dark Magician + Buster Blader

Cyber Twin Dragon
  Cyber Dragon + Cyber Dragon

Blue-Eyes Ultimate Dragon
  Blue-Eyes + Blue-Eyes + Blue-Eyes

Chimeratech Overdragon
  Cyber Dragon + Machine selector (7)

UFOroid Fighter
  UFOroid + Warrior selector (15)
```

### 39.3 Scope of the standard table

The standard table supports two- and three-material-spec recipes.

Exceptional Fusion families absent from the standard table include representative Contact/Union/4+-material cases such as:

```text
F.G.D.
XY / XYZ / XZ / YZ / VW / VWXYZ combinations
Elemental HERO Electrum
Neos Contact Fusion family
```

These should be treated as **advanced/custom procedure paths**, not first-version data recipes.

### 39.4 Patcher strategy

The lookup around `0xA0454` scans the fixed recipe array. The base/count references are concentrated enough to make relocation practical:

```text
copy vanilla table to appended PRX space
append new recipes
patch new base
patch new count
preserve old VAs
```

A standard Fusion should require **no new MIPS for the summon recipe itself**.

---

## 40. Standard Ritual recipe system

### 40.1 Table

Base:

```text
libduel_eng:0x10AFAC
```

Vanilla:

```text
26 nonzero packed recipes + zero terminator
```

Format:

```c
uint32_t recipe;

ritual_monster_id =  recipe        & 0x1FFF;
ritual_spell_id   = (recipe >> 13) & 0x1FFF;
required_level    = (recipe >> 26) & 0x3F;
```

All 26 stored required levels match the corresponding Ritual Monster's `CARD_Prop.level`.

### 40.2 Relationship direction

The table is fundamentally:

```text
Ritual Monster -> Ritual Spell + required level
```

A Ritual Spell may therefore have multiple compatible Ritual Monsters.

`End of the World`, for example, appears in separate recipes for Ruin and Demise.

### 40.3 Generic Ritual Spell package

The standard Ritual Spell family shares:

```text
slot0 = 0xAC4A8
slot1 = 0
slot2 = 0xAC410
slot3 = 0
slot4 = 0
```

and generally a shared secondary registration around:

```text
secondary.g3 = 0x15B3C
```

with card-specific exceptions.

The standard package handles the generic Ritual workflow: legality, candidate selection, tribute/material level logic, consumption and valid Special Summon continuation.

### 40.4 Generic ritual-spell compatibility

The Ritual matcher contains special generic paths for spells such as Contract with the Abyss / Earth Chant, checking the target Ritual Monster's attribute rather than requiring a one-to-one spell ID match.

This demonstrates that the subsystem is more generic than simple hardcoded card pairs.

### 40.5 Patcher strategy

The original table is immediately followed by another data region. Therefore:

```text
do not append in place
copy to PRX expansion space
append new packed recipe(s)
append zero terminator
patch base references
```

A standard new Ritual recipe should require no new MIPS for the Ritual mechanics.

---

# Part III — Interface to Phase 3

## 41. Why Phase 1 and Phase 2 are not enough for Effect Monsters/Spells/Traps

Phase 1 describes what a card **is**.

Phase 2 describes how the engine lets the card **enter play / be Set / be activated / be summoned**.

The actual unique card behavior remains in the native effect system.

The already established main registration format is:

```c
typedef struct CardEffectEntry {
    uint32_t card_id;
    void *slot0;
    void *slot1;
    void *slot2;
    void *slot3;
    void *slot4;
} CardEffectEntry; // 24 bytes
```

The current practical roles are:

| Slot | Operational role |
|---|---|
| `slot0` | resolution / operation coroutine; central lifecycle treats it as a state-machine stage |
| `slot1` | candidate/target predicate |
| `slot2` | activation/feasibility |
| `slot3` | lifecycle stage A; successful result is persisted in the runtime effect context; exact gameplay name open |
| `slot4` | lifecycle stage B; successful result is persisted in the runtime effect context; exact gameplay name open |

Cards can have multiple main records in different groups and optional secondary registrations. Copying only `slot0` is not a faithful clone of a multi-part effect.

Phase 3 will focus on creating new logic for these contracts while reusing Phase-1/2 infrastructure.

---

# Part IV — New-card modding matrix

## 42. Required work by card type

| New card type | Phase-1 data | Phase-2 play/summon work | Effect registration | New MIPS for play/summon? | New MIPS for effect? |
|---|---|---|---|---|---|
| Normal Monster | Full static record/resources | none beyond generic Normal/Tribute/Set | none | **No** | No |
| Normally summonable Effect Monster | Full monster data | none | according to effect | **No** | Usually |
| Existing-family self-Special Monster | Full monster data + consistent Genre | classifier/provider/execution wiring; optional registry entry | only non-summon effects | **No**, if procedure is reusable | As needed |
| Self-Special with new predicate | same | existing procedure + new candidate predicate | non-summon effects | **Small callback** | As needed |
| Completely novel self-Special | same | new availability/procedure coroutine, but common placement/history remains | non-summon effects | **Yes** | As needed |
| Standard non-effect Fusion | `kind=2` + resources | add Fusion recipe | none | **No** | No |
| Standard effect Fusion | `kind=3` | add Fusion recipe | effect package | **No** | Usually |
| Contact / 4+ exceptional Fusion | Fusion data | dedicated procedure path | as needed | **Likely yes** | As needed |
| Standard non-effect Ritual | `kind=4` | packed Ritual recipe + Ritual Spell | generic Ritual Spell package | **No** | No |
| Standard Ritual Effect | `kind=5` | same | monster effect package | **No** | Usually |
| Normal Spell | `kind=13`, `icon=0` | generic Activate/Set/cleanup | effect package | **No** | Usually |
| Quick-Play Spell | `kind=13`, `icon=5` | generic subtype timing | effect package | **No** | Usually |
| Continuous Spell | `kind=13`, `icon=4` | generic persistence | ongoing effect package | **No** | Usually |
| Equip Spell | `kind=13`, `icon=3` | generic persistence/relation support | target/relation/effect package | **No** | Usually |
| Field Spell | `kind=13`, `icon=2` | generic field/persistence handling | ongoing effect package | **No** | Usually |
| Ritual Spell | `kind=13`, `icon=6` | Ritual recipe/system | generic Ritual package if standard | **No** | No for standard behavior |
| Normal Trap | `kind=14`, `icon=0` | generic Set/timing | main + secondary/event registration | **No** | Usually |
| Continuous Trap | `kind=14`, `icon=4` | generic persistence | effect package | **No** | Usually |
| Counter Trap | `kind=14`, `icon=1` | generic Counter response class | effect/event package | **No** | Usually |

---

## 43. Recommended patcher capability tiers

### Tier 0 — Resource-only cards

Supported without new native logic:

```text
Normal Monster
standard non-effect Fusion
standard non-effect Ritual (+ standard Ritual Spell)
```

### Tier 1 — Reuse existing native behavior

```text
clone/reuse an exact native effect package
reuse an existing self-Special family
standard Ritual package
standard Fusion recipe
```

### Tier 2 — Small new native callbacks

```text
new material/candidate predicate
new simple target filter
new simple operation composed from known primitives
```

### Tier 3 — Fully custom native procedures/effects

```text
new summon procedure coroutine
new effect coroutine
new event/secondary registration logic
advanced Contact/exceptional Fusion
```

This tiering should be reflected in PSP Modding Studio rather than presenting every custom card as equally difficult.

---

# Part V — Corrections and superseded findings

## 44. Findings that must no longer be used

### 44.1 `CARD_Genre bit33` is not proven gameplay enforcement

**Old interpretation:** bit33 directly blocks Normal Summon.  
**Current interpretation:** bit33 is canonically labeled “Cannot perform Normal Summon” but the observed gameplay enforcement uses EBOOT class/Card-ID rule code.

### 44.2 `secondary.g6` is not “the summon group”

Secondary groups are generic engine registration surfaces. BLS/Chaos sharing a g6 handler is evidence about that handler, not about the whole group.

### 44.3 `CMD 0x50` is not Dust-Tornado-specific

It is used by the ordinary Spell/Trap Set path. Dust Tornado reuses the generic placement machinery.

### 44.4 `CMD 0x4F` is not unreferenced

A core producer was found. Its handler performs live card/Monster Zone instantiation.

### 44.5 `CMD 0x52 = Special Summon` was too strong

The old label should not be used as the physical summon primitive. The summon subsystem is a multi-stage context/placement/event pipeline.

### 44.6 `CMD 0x43 = negate` is not reliable

The earlier semantic label became contradictory during summon tracing. Do not use it as an SDK primitive until independently re-normalized in Phase 3.

### 44.7 A generic runtime “bit 5 = properly summoned” interpretation was wrong

A field runtime flag encountered in an earlier path also participates in Skill Drain/effect state and is not the proper-summon marker.

The relevant persistent revival-history contract identified in Phase 2 is descriptor bit:

```text
0x4000
```

### 44.8 Self Special Summon is not implemented in the normal effect slots

Aqua Spirit and similar cases demonstrate that summon procedures may exist entirely in the summon subsystem even when the card has unrelated main effect callbacks or no effect registrations.

### 44.9 The four main groups are not card-type tables

**Superseded model:** infer group names from the dominant Monster/Spell/Trap population.  
**Current model:** the group is a 2-bit **runtime effect-context category** carried by the effect/card descriptor and can be changed by engine paths before lookup. The same Card ID may therefore have records in multiple groups for different runtime contexts.

### 44.10 `slot3` / `slot4` are not merely interchangeable boolean checks

They occupy distinct ordered lifecycle stages and successful results are persisted in distinct runtime-context flag bits before `slot0`. Their exact gameplay semantics remain open, so labels such as `cost` or `target-builder` are still hypotheses rather than specification facts.

### 44.11 A secondary registration handler is not the resolution callback

Secondary scanners build/adapt an effect context, invoke the secondary handler as an availability/registration predicate, and may enqueue normal action code `3`. Resolution then converges on the main effect package. Cloning only the secondary handler is therefore not a faithful clone of an effect.

### 44.12 Action code `0` is not an unused/default action

Action bit `0x001` is the Attack action. The generic action executor has no normal case-0 operation because attack execution is owned by the battle state machine. A no-op dispatcher branch must not be used as evidence that the action code is unused.

---

# Part VI — PRX expansion strategy

## 45. General rule

Do **not** insert bytes between existing allocated PRX objects.

Existing code/data uses virtual addresses and PSP relocation records. Moving old objects risks breaking references.

The conservative expansion strategy already statically validated for the main effect tables is:

```text
preserve all old VAs
extend the loadable segment
place copied/expanded data in new appended VA space
patch only known table-base/count references
add required relocation entries for new pointers
```

Observed relocation types include:

```text
R_MIPS_32   callback/data pointers
R_MIPS_26   call/jump targets
R_MIPS_HI16
R_MIPS_LO16
```

This same strategy is appropriate for:

```text
main effect tables
Card-ID callback registries
Fusion recipes
Ritual recipes
future custom code/data
```

---

# Part VII — Phase status

## 46. Phase 1 status

For the PSP Modding Studio new-card goal:

| Area | Status |
|---|---|
| External/internal Card ID model | **Complete** |
| EHP member structure | **Complete for required members** |
| `CARD_Prop` layout | **Complete for active TF1 values** |
| kind/attribute/type/icon | **Complete for active TF1 values** |
| Genre storage and canonical labels | **Complete** |
| Genre gameplay-enforcement semantics | **Deliberately separated; not assumed** |
| Password | **Complete** |
| Text/index | **Complete** |
| Sort/Top | **Complete enough to rebuild** |
| SamePict | **Complete** |
| Artwork Card-ID indexing | **Complete enough for add/alias workflow** |
| Rarity tier names | **Nonblocking open detail** |

**Phase-1 conclusion:** modding-complete.

---

## 47. Phase 2 status

| Area | Status |
|---|---|
| Generic action namespace | **Substantially decoded**: Attack, self-Special, Activate, Normal, Flip, Monster Set, S/T Set, two battle-position variants and Surrender identified; code `1` remains semantically internal/open |
| Attack | **Battle-state-machine ownership identified** |
| Normal Summon | **Modding-complete** |
| Tribute/standard Normal path | **Modding-complete for standard cases** |
| Monster Set | **Modding-complete** |
| Flip Summon | **Action + generic continuation identified** |
| Change Battle Position | **Action family identified; exact direction enum remains open** |
| Surrender | **Action identified and DLG-anchored** |
| Self Special availability | **Architecture identified** |
| Existing self-Special family reuse | **Modding-capable** |
| New self-Special predicate | **Architecture identified** |
| Generic Monster Zone placement | **CMD 0x4F family identified** |
| Summon events | **Normal/Flip/Special/Set identified** |
| Proper-summon/revival history | **Operational contract identified (`0x4000`)** |
| Spell/Trap Activate | **Modding-complete framework** |
| Spell/Trap Set | **Modding-complete (`CMD 0x50` family)** |
| S/T subtype timing/persistence | **Modding-complete for standard subtypes** |
| Main effect-context groups | **Runtime-context architecture proven; operational roles for g0/g1/g2/g3 substantially identified; canonical names remain open** |
| `slot3` / `slot4` | **Sequencing + persisted lifecycle result identified; exact semantic names open** |
| Secondary registration surfaces | **Architecture identified; g0/g1 response/chain, g4/g5 battle timing, g6 general provider, g2/g3/g7 phase hooks partially classified** |
| Standard Fusion | **Data recipe understood** |
| Standard Ritual | **Data recipe + generic package understood** |
| Contact/exceptional Fusion | **Deferred/advanced** |
| Every unusual summon/effect-timing exception | **Not required for v1** |

**Phase-2 conclusion:** modding-complete for the first new-card patcher architecture. The residual open items are mainly exact enum/event naming (`action 1`, battle-position direction, exact phase names for `secondary.g2/g3/g7`, exact battle subwindows for `g4/g5`) rather than missing play/summon architecture.

---

# Part VIII — What Phase 3 must solve

## 48. Remaining primary obstacle

For ordinary new cards, the largest unsolved problem is no longer:

```text
How do I put this card in the database?
How does it get Normal Summoned?
How do I Set a Trap?
How do I Fusion/Ritual Summon a standard new monster?
```

The largest problem is:

```text
How do I define a genuinely new card effect?
```

Phase 3 should therefore focus on:

1. finalizing the **semantic** contract of the per-effect callback ABI, especially slot3/slot4 payload meaning (call shape and ordering are now substantially known);
2. correcting/revalidating the native Duel Command catalog in light of Phase-2 discoveries;
3. decoding movement destinations/reasons and persistent runtime effect records;
4. defining a small supported SDK of native primitives;
5. generating new MIPS callbacks;
6. appending code to the PRX;
7. adding relocation records;
8. inserting new main/secondary registrations;
9. proving one fully original card end-to-end.

A suitable first proof is deliberately simple but compositional:

```text
Normal Spell
Target 1 monster your opponent controls;
banish it, then draw 1 card.
```

It exercises:

```text
static Spell metadata
generic Activate lifecycle
slot2 legality
slot1/slot4 target construction
CardRef validation
banish/move primitive
draw primitive
standard post-resolution cleanup
```

without requiring a new summon procedure.

---

# Appendix A — Core address index

| Area | Address | Current role |
|---|---:|---|
| EHP loader | `EBOOT 0x471A0..0x47420` | resolves cardinfo members by name |
| Card ID -> internal | `EBOOT 0x4743C` | `CARD_IntID[id-4000]` |
| Genre label | `EBOOT 0x47940` | Genre index -> DLG 701+index |
| Genre bit test | `EBOOT 0x479EC` | test one of 48 Genre bits |
| summon restriction classifier | `EBOOT 0x49640` | Card-ID-specific/special summon classification |
| summon class/rule helper | `EBOOT 0x499B4` | coarse card/summon classification |
| Normal/Set rule gate | `EBOOT 0x49A18` | ordinary summon/set legality category gate |
| Normal/Set action provider | `libduel_eng 0x235E8` | provides `0x10/0x40` |
| self-Special action provider | `libduel_eng 0x23F90` | provides `0x04` |
| generic action dispatcher | `libduel_eng 0x48B68` | dispatches action codes |
| Attack legality/target gate family | `libduel_eng 0xE4994 / 0xE4E0C` | provides/filters action bit `0x001`; battle state machine owns execution |
| internal action-1 selector | `libduel_eng 0x470F0` | selection/resource interaction path; exact public semantic name open |
| Flip Summon action executor | `libduel_eng 0x2FC7C -> 0x2183C` | action code `5`; converges on Flip Summon event/type `0x20` |
| battle-position action executor | `libduel_eng 0x2FDD4 -> 0xC256C` | action codes `8/9`; emits `CMD 0x34` |
| Surrender executor | `libduel_eng 0x2FF40` | action code `10`; turn-threshold + DLG 82 anchor |
| self-Special execution dispatcher | `libduel_eng 0x2AD94` | chooses procedure coroutine |
| representative procedure coroutine | `libduel_eng 0x28BC8` | selection/payment/procedure flow |
| rule registry lookup | `libduel_eng 0xB8B58` | Card ID -> rule callback |
| rule registry wrappers | `libduel_eng 0xB8BC8 / 0xB8C28` | invoke registry callback |
| rule registry base | `libduel_eng 0x10B018` | sorted Card ID/callback data |
| elemental candidate callback | `libduel_eng 0xAF634` | Attribute-parameterized candidate enumeration |
| summon context initializer family | `0x2161C / 0x219D8 / 0x21BE4 / 0x21BF0` | build common summon runtime state |
| Monster placement command handler | `libduel_eng 0xD6E50` | `CMD 0x4F` handler |
| live Monster record initializer | `libduel_eng 0xDE6CC` | initializes 20-byte field record |
| revival legality representative | `libduel_eng 0xE9A88` | static + runtime graveyard legality |
| Spell/Trap hand activation adapter | `libduel_eng 0x659F4` | build activation context |
| Spell/Trap field activation adapter | `libduel_eng 0x64150` | build activation context from field |
| generic S/T activation legality | `libduel_eng 0x644DC` | timing/subtype/runtime rules |
| effect feasibility wrapper | `libduel_eng 0x49520` | slot2 + optional slot1 scan |
| main effect lookup | `libduel_eng 0x48D74` | selects 2-bit runtime context group then binary-searches Card ID |
| main slot1 wrapper | `libduel_eng 0x48F1C` | candidate/target predicate |
| main slot3 wrapper | `libduel_eng 0x49644` | lifecycle stage A |
| main slot4 wrapper | `libduel_eng 0x496C4` | lifecycle stage B |
| main slot0 wrapper | `libduel_eng 0x49744` | operation/resolution coroutine |
| secondary scanner helper family | `libduel_eng 0x10C20 / 0x1BF60` | builds context, checks handler, can enqueue action code `3` |
| secondary g0 scan | `libduel_eng 0x11000` | generic response/chain registration surface |
| secondary g1 scan | `libduel_eng 0x11068` | response/chain registration surface |
| secondary g2 scan | `libduel_eng 0x1C79C` | turn/phase state-machine hook |
| secondary g3 scan | `libduel_eng 0x18434 / 0x1C8AC` | phase/action availability surface |
| secondary g4/g5 scans | `libduel_eng 0x1C918 / 0x1C958` | battle-timing surfaces |
| secondary g6 scans | `libduel_eng 0x1C9C4 / 0x1CA60` | general provider; filtered and unfiltered variants |
| secondary g7 scan | `libduel_eng 0x1D40C` | late-turn/phase-maintenance hook |
| S/T Set action executor | `libduel_eng 0x2FCB8` | action code 7 path |
| generic S/T Set helper | `libduel_eng 0xC0260` | emits generic Set placement command |
| S/T Set command handler | `libduel_eng 0xD7260` | `CMD 0x50` handler |
| post-resolution persistence classifier | `libduel_eng 0x4A6AC` | persistent vs standard cleanup source |
| Fusion recipe lookup | `libduel_eng 0xA0454` | scans standard Fusion recipe array |
| Fusion recipe base | `libduel_eng 0x10ACB4` | 94 × 8-byte records |
| Ritual recipe base | `libduel_eng 0x10AFAC` | 26 packed recipes + terminator |
| generic Ritual slot0 | `libduel_eng 0xAC4A8` | standard Ritual resolution |
| generic Ritual slot2 | `libduel_eng 0xAC410` | standard Ritual activation/feasibility |
| common Ritual secondary | `libduel_eng 0x15B3C` | standard family registration in common cases |

---

# Appendix B — Safe first-version support policy

The first PSP Modding Studio implementation should **explicitly support**:

```text
unused Card IDs within 4000..6957
artwork IDs preferably within 4007..6957

Normal Monsters
ordinary Effect Monsters
Normal/Quick/Continuous/Equip/Field Spells
Normal/Continuous/Counter Traps
standard 2-3 spec Fusion recipes
standard Ritual recipes
reuse of known self-Special procedure families
custom effect callbacks once Phase 3 SDK exists
```

It should mark as **advanced/not yet guaranteed**:

```text
new external IDs above 6957
Contact Fusion
4+ material standard-Fusion representations
novel self-Special procedure state machines
unusual persistent Normal Spell/Trap lifecycle exceptions
unmapped Toon/Spirit/Union edge cases
```

This keeps the first implementation aligned with what is actually statically supported rather than pretending the engine is completely decoded.

---

# Appendix C — Minimal conceptual new-card descriptor for the tool

The editor can expose a logical model such as:

```c
typedef struct TF1NewCardDefinition {
    CardId external_id;

    // Phase 1
    CardKind kind;
    Attribute attribute;
    MonsterType type;
    uint8_t level;
    SpellTrapIcon icon;
    int atk;
    int def;
    uint8_t rarity_raw;
    uint64_t genre_flags;
    uint32_t password;

    LocalizedText text;
    ArtworkConfig artwork;

    // Phase 2
    enum {
        PLAY_STANDARD,
        SELF_SPECIAL_EXISTING_FAMILY,
        SELF_SPECIAL_CUSTOM,
        FUSION_STANDARD,
        FUSION_ADVANCED,
        RITUAL_STANDARD
    } play_model;

    optional FusionRecipe fusion;
    optional RitualRecipe ritual;
    optional ExistingProcedureRef summon_procedure;

    // Phase 3
    optional NativeEffectDefinition effect;
} TF1NewCardDefinition;
```

This is not a native TF1 struct. It is the recommended **PSP Modding Studio abstraction** over the multiple native formats described in this specification.

---

**End of consolidated Phase 1 + Phase 2 specification — revision 1.1.**
