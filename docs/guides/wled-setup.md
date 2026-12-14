# WLED setup

[Back to README](../../README.md) · [Documentation index](../README.md)

## Set up your strip

### Connecting to WLED

Both the plugin (`[network]` in the ini) and the companion app's **Set up** screen want the same
two values:

- **WLED host**: your WLED controller's own IPv4 address on your LAN. This is *not* the PS4's
  address, and it isn't a hostname. Use plain dotted-decimal, because no `mDNS` or `.local`
  resolution is done.
- **WLED port**: defaults to **4048**, WLED's DDP port. Leave it alone unless you've moved WLED
  off its default.

This project speaks DDP (Distributed Display Protocol, originally specified by 3waylabs) only. It
does not use WLED's older Hyperion-style UDP-raw input or an Adalight serial protocol, and there
is no PS4 USB-serial path here. DDP is the simplest reliable fit for a plugin that has to run
inside someone else's game process every frame. See [WLED's own docs](https://kno.wled.ge/) for
how it implements the receiving side.

WLED needs no special "realtime mode" toggle. A DDP packet arriving on port 4048 puts the
affected LEDs into realtime override on its own. If packets stop, WLED falls back to its previous
state, or to its configured realtime-timeout color (see [Help](../../README.md#help)).

### LED strip layout

Under `[layout]` in the ini, or **Set up**, then **LED strip layout** in the app:

| Setting | What it means |
|---|---|
| `led_count_top/right/bottom/left` | How many physical LEDs run along each screen edge. These have to match how many LEDs you actually own and where you cut or split the reel. Not a guess, not "close enough." |
| `led_start_corner` | Which corner physical LED index 0 sits at: `bottom_left`, `bottom_right`, `top_left`, `top_right`. |
| `led_direction` | Which way the strip runs from that corner: `clockwise` or `counterclockwise`. |
| `led_offset` | If the light show is *correct but rotated* around the border by a fixed number of LEDs, adjust this instead of the two settings above. It's a cheap way to nudge alignment without re-deriving start corner and direction from scratch. |
| `color_order` | Match your strip's actual wiring: `RGB`, `RBG`, `GRB`, `GBR`, `BRG` or `BGR`. Most WS2812B/NeoPixel strips are `GRB`, despite the name. |

Getting **any one** of start corner, direction or color order wrong tends to look like all three
are wrong: colors land in roughly the right *area* but the fine detail is scrambled and channels
look swapped. Fix them one at a time against **Test Strip**'s live preview rather than guessing
at a combination.

