# Simple Rich Text v2 — documentation


## 1. What it is

`USimpleRichTextBlockV2` is a regular `RichTextBlock` with a convenient segment editor. Instead of hand-written tags you work with a list of **segments**: each has a text, a style from the style table and optional overrides (color, font, typeface, size). Everything else (style table, decorators, images, wrapping) stays standard.

New in v2:

- styles from the style table (`Text Style Set`) in segments and in Details;
- standard markup in `Text` is never erased; whatever you wrote by hand is read once and becomes segments (marked as *custom*);
- super tags `[[Style]] … [[/]]` with real style nesting;
- inline inserts: subscript / superscript, button, picture, UMG widget, any Slate widget through a registry;
- TypeWriter: the text appears gradually.

## 2. Quick start

1. Add **Simple Rich Text Block V2** to a UMG widget (category *Simple*).
2. For table styles, set `Text Style Set`, as on a normal RichTextBlock.
3. In Details, section *Content*, press **Add segment**, type the text, pick a color, open the gear for style, font, typeface and size.
4. The `Text` field stays available: the resulting markup is written into it, and you can type into it by hand.

## 3. Segment model

| Field | Purpose |
|---|---|
| `Kind` | `Text`, `GroupStart` or `GroupEnd` (see "Groups") |
| `Text` | Segment text |
| `StyleName` | Row of the style table. `None` = default style |
| `bOverrideColor` / `Color` | Override the color of the style |
| `Font` / `Typeface` / `Size` | Override font, typeface, size (empty / `None` / `0` = not overridden) |
| `bCustom` | The segment was found in text written by hand. Does not change how it works |
| `TagName` / `Attributes` / `bSelfClosing` | A foreign tag (image, widget, third-party decorator) and its attributes |

Override rule: **whatever is not set comes from the style; whatever is set replaces only that one parameter of the style.** Choosing a style disables nothing in Details.

## 4. How segments are written into `Text`

The standard syntax is used wherever it is enough:

| Segment | Written as |
|---|---|
| plain text | the text itself |
| style only | `<Style>text</>` |
| style and/or overrides | `<seg st="Style" c="RRGGBBAA" f="path" tf="Bold" s="32">text</>` |
| foreign tag | `<tag attrs>text</>` or `<tag attrs/>` |

The `<seg>` tag appears only when something has to be added to a style, when the style name cannot be written as a tag, or when the text contains `[[`. Text with line breaks gets its own tag on every line (the RichText parser works line by line). The characters `\ < >` and `[[` are escaped.

## 5. The Details editor

Segment row: `[marker] [text] [checkbox + color] [gear] [+] [−]`.

- Marker `C` = custom segment, `<>` = segment with a foreign tag.
- Gear: submenu **Style from table** (rows of the table), **No style**, overrides (font, typeface, size), **Standard tag** (`bCustom`, `TagName`, `Attributes`, `bSelfClosing`).
- Header buttons: **Add segment**, **Add group**, **Detect standard markup**.
- Input modes: **Per Segment** (own field per segment) and **Single Field + Separator** (one field, pieces split by a separator go to the text segments in order; custom and normal segments behave the same).

## 6. Text written by hand (custom segments)

`Text` is read **once**, when it was changed from outside (edit in Details, `SetText`, load, the **Detect standard markup** button, `DetectFragments`). Found fragments become segments right away, and no parsing is needed afterwards:

- `<seg …>` → normal segment;
- `<Style>text</>` and plain text → custom segment;
- any other tag (`<img id="…"/>`, decorators of other plugins) → custom segment with `TagName` and `Attributes`;
- `[[…]]` → group nodes.

`Text` stays exactly as you wrote it until you change the segments. Automatic reading on `Text` edits is controlled by `bAutoDetectFragments`; if it is off, hand-written text around the segments is simply kept.

The **filter** `ESimpleRichTextSegmentFilter` (`All`, `IgnoreCustom`, `OnlyCustom`) is available on mass operations and output methods.

## 7. Groups and super tags (nested styles)

The standard parser cannot nest tags, so nesting has its own syntax in double square brackets:

```
[[Warning]] warning [[c="FF0000FF"]] red [[/]] Warning again [[/]] plain text
```

- `[[Style]]` opens a group with a style; `[[Style c=".." f=".." tf=".." s=".."]]` adds overrides; `[[c=".."]]` or `[[span c=".."]]` adds overrides only, on top of what is in effect.
- `[[/]]` closes the last open group and returns to what was before it.
- Groups nest to any depth. Super tags **stay in `Text` as written** and are kept in the segment list as `GroupStart` / `GroupEnd` nodes, so changing the style of an outer group changes everything inside it.

Inheritance: a segment without its own style gets the style and overrides of the group, its own overrides win. A segment with its own style takes nothing from the group. A group with its own style starts from scratch; a group without a style adds to its parent.

The widget is given the flattened markup while `Text` itself is not changed. A super tag cannot be placed inside the content of a standard tag.

## 8. Inline inserts

They work automatically; nothing has to be added to `Decorator Classes`.

| Tag | What it does | Attributes |
|---|---|---|
| `<sub>2</>` | subscript | `st c f tf s`, `sc` = scale (0.65) |
| `<sup>2</>` | superscript | same as `sub` |
| `<btn id="Buy">Buy</>` | button; a click raises `OnSegmentButtonClicked(ButtonId)` | `id`, label style |
| `<pic src="/Game/UI/Icon.Icon" w="24" h="24"/>` | texture or material | `src`, `w`, `h` |
| `<widget class="/Game/UI/WBP_X.WBP_X_C"/>` | UMG widget | `class` |

The standard `<img id="…"/>` works as usual (needs `RichTextBlockImageDecorator` in `Decorator Classes`) and is kept as a segment with `TagName`. The tags `sub`, `sup`, `btn` take the style of the surrounding group; the others inherit nothing.

**Third-party Slate widgets** (C++):

```cpp
FSimpleRichTextWidgetRegistryV2::Register(TEXT("Rating"),
    [](const TMap<FString, FString>& Attrs, const FString& Content, const FTextBlockStyle& Style) -> TSharedRef<SWidget>
    {
        return SNew(SMyRatingWidget).Value(FCString::Atoi(*Attrs.FindRef(TEXT("value"))));
    });
// then in the text: <Rating value="4"/>
```

Unregister with `FSimpleRichTextWidgetRegistryV2::Unregister(TEXT("Rating"))`.

## 9. TypeWriter

Category *Typewriter* in Details. It works on the final markup of the widget, so it treats our tags and the standard ones alike, with or without segments.

| Property | Purpose |
|---|---|
| `bTypewriterEnabled` | turn it on |
| `TypewriterUnitsPerSecond` | speed, units per second |
| `TypewriterDirection` | `Forward` / `Backward` |
| `TypewriterStartDelay` | delay before the start |
| `bTypewriterAutoPlay` | start by itself when the text changes / is shown |
| `bTypewriterKeepLayout` | the part not shown yet is transparent and keeps its place (lines do not jump) |
| `bTypewriterPreviewInDesigner` | also run in the designer preview |

A unit is one character or one whole inline widget (`sub`, `sup`, `btn`, `pic`, `widget`, registry tags, `<img/>`). Events: `OnTypewriterFinished`, `OnTypewriterStep(RevealedUnits, TotalUnits)`.

Methods: `PlayTypewriter`, `PauseTypewriter`, `ResumeTypewriter`, `SkipTypewriter`, `ResetTypewriter`, `SetTypewriterEnabled`, `SetTypewriterSpeed`, `SetTypewriterDirection`, `IsTypewriterPlaying`, `IsTypewriterFinished`, `GetTypewriterProgress`, `GetTypewriterTotalUnits`.

## 10. Method reference (Blueprint and C++)

**Segment list:** `SetSegments`, `AddSegment`, `InsertSegment`, `RemoveSegment`, `ClearSegments`, `GetSegmentCount`.
A new segment without a font inherits font and typeface, without a size the size, from the closest previous text segment that has no style and no foreign tag.

**One segment:** `SetSegmentText`, `GetSegmentText`, `SetSegmentColor`, `SetSegmentSize`, `ClearSegmentOverrides`, `SetSegmentFormat`, `SetFormats` (format N → segment N, extra segments get the last format).

**Styles:** `SetSegmentStyle`, `GetSegmentStyle`, `GetStyleRowNames`, `HasStyleRow`.

**Mass operations** (last parameter is `Filter`): `SetAllSegmentsColor`, `SetAllSegmentsSize`, `SetAllSegmentsStyle`, `ClearAllSegmentOverrides`. They act on text nodes; groups are not changed.

**Custom and foreign tags:** `DetectFragments`, `IsSegmentCustom`, `SetSegmentCustom`, `GetSegmentTag`, `SetSegmentTag`, `AddSegmentTag`.

**Inserts:** `AddSubscript`, `AddSuperscript`, `AddButton`, `AddPicture`, `AddUserWidget`.

**Groups:** `AddGroupStart`, `AddGroupEnd`, `WrapSegmentsInGroup`, `GetSegmentKind`.

**Output:** `GetSegmentIndices`, `GetSegmentsFiltered`, `GetCustomSegments`, `GetSegmentCountFiltered`, `BuildMarkup`, `BuildMarkupFiltered`, `GetPlainText`, `GetPlainTextFiltered`.

**Single Field:** `SetCombinedText`, `SetCombinedTextWithFormats`.

The standard `SetText` accepts any markup, super tags included, and reads it into segments.

## 11. Limitations

- A segment with a foreign tag is drawn by the foreign decorator: our style and overrides do not apply to it.
- A super tag cannot be placed inside the content of a standard tag.
- If `Text` has a delegate binding in UMG, showing the flattened text replaces it.
- TypeWriter shows the texts inside `sub`, `sup`, `btn` as a whole, not by character; inline widgets are recreated on every step.
- `<widget>` is created in the widget's world; the designer preview may have no world.
- Platform: Windows (Win64). UE versions: 5.6, 5.7, 5.8.
