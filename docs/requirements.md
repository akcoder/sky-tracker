# Sky Tracker — Design Requirements (rev 4.5)

## Changes in rev 4.5
- 4.6.65 (unreleased): the ISS and Tiangong pass line on the map is dashed instead of solid (UI-24). the Poker Flat camera loads again (it said "No picture named by the camera"): the unit's secure connection to its site failed; a failed connection is now tried again with TLS 1.2 only (NET-17b). when the camera cannot be reached the viewer says so (UI-75). the Moon picture loads again ("could not reach NASA"): NASA retired the service the unit asked for the picture; the unit now finds the hour's picture in NASA's yearly set itself and works out the phase, age and distance (UI-60c).
- 4.6.64 (released): a Starship catch animation, after the real one: a ship comes in tilted on a diagonal, tail-first on a thin pale plume, straightens and drops beside the tower while its two arms close round it, with steam as the engines cut (Play Starship Catch Animation, web page only; UI-93). a picture download no longer fails part way for lack of internal RAM (the decoder's and the network task's stacks are smaller) (NET-16d). the hourly firmware check waits for a download in progress instead of cutting it off (NET-14). more free internal RAM (20 -> 33 KB) by keeping the Wi-Fi driver out of IRAM (NET-19). the Moon picture loads again: NASA's server now accepts only TLS 1.3 and the firmware spoke only TLS 1.2 ("could not reach NASA"); TLS 1.3 is on (NET-17). the axolotl's eaten things regrow on the map only after it has swum off the screen (they came back while it was still leaving) (UI-91). a picture that could not be fetched ("could not reach NASA") is asked for again after 15 s while the viewer or a card is open, not 90 s: the viewer closes after a minute untouched, so it never got a second try (UI-59g). the UFO stays until its last line has been on screen for over two seconds, before it flies off (UI-90). the planet parade alert and its card say which planets are in it (UI-43). what the UFO beams up starts at the size it had on the map and does not jump (UI-90). the black-and-white pictures on the On this day cards (14 of 106: Gagarin, Earthrise, Luna 3, Mariner 9 ...) load: the ROM's JPEG decoder takes colour only, so a private copy of the newer one decodes the greyscale files (UI-77b). Mariner 9's card shows the spacecraft, not a grey Mars photo that looked like an asteroid (UI-77b). an event or launch card has a "QR code" button instead of a 120 px code (3 px a module cannot be scanned on this screen, even with a white margin): it opens the code on a white screen, 424 px, closing on a tap or after a minute (UI-80d). The Sky, Satellites and ISS entities are on the web page only, no longer sent to Home Assistant (NET-1b). A Starship launch card says when its upper stage is to be caught by the tower, and the catch scene plays at the time Launch Library gives for the attempt (UI-94).
- 4.6.63 (released): an axolotl and Audrey (a man-eating plant) visit the map with the octopus, the dinosaur, the UFO and the cat: a visit in six each (UI-91, UI-92). the Moon no longer shows outside the sky disc as it rises or sets: the rim mask followed the Moon's last place, not its new one (UI-6b). Every critter paints a little faster (the soft-edged line primitive skips a square root and a division a pixel). the Moon-near-a-planet-or-star alert ("Moon near Regulus this morning") opens a details card saying when they are closest, how far apart, and what the star is (constellation, magnitude, distance, a fact) (UI-49b).
- 4.6.62 (released): a value that changes on the screen crossfades (the old text fades out, the new one fades in over half a second): the layer counts on the right (SAT, SL, GEO) and the almanac lines (Sun and Moon rise and set, the Moon phase), as the clock and the alerts already did (UI-88). When the cat destroys the disc the layer counts crossfade to zero and back as it returns (UI-90). The cat's beams are drawn along their whole length (the redraw box covered only their ends, so the disc seemed to blow up before the beam reached it); the visit log says which shot lands on what. The On this day card's picture is asked for at the front of the network queue (it waited behind the background refreshes), the card's "Loading the picture..." line goes as soon as the picture starts to arrive (it stayed up to 1.6 s under a picture that was already showing), and closing the card while the picture is arriving no longer frees the buffer the download is writing to (UI-77b).
- 4.6.61 (released): a firmware update stops a visit that is playing (nothing animates while it is written). the cat (UI-90): lines before the big shot and on leaving (including the Alderaan one), it weaves and bobs on its way, picks targets that are not under it where it hovers and fires, fires the big shot from the edge or corner it leaves by (outside the disc), and its bubble sits above its ears or, with no room, beside it. The cat redraws only the box round the comet and cat (was nearly the whole screen: 184 kpx a frame, 11.7 fps; now 91 kpx, 13.9 fps), the blast's flash and debris stay inside the shock and the disc, a shot that lands and the disc coming back copy a patch of the map into the backdrop (taken once when the visit starts, 160 ms before it plays) instead of retaking the whole screen, which stopped the cat for 155 ms a time (longest gap 331 ms, now 100 to 170 ms); the cat always has 2 to 4 targets (bright stars make up what the map has too few of); and the visit log prints a line a second (frames, painting time, longest gap). The dinosaur dips its head to eat what it hunts (two new head-down poses, made by tools/gen_dino_dip.py from the standing pose; it chews with the head down at the target, which is now level with its mouth) (UI-85c). The Octopus Visits switch is now Critter Visits (it gates the octopus, UFO and cat visits), and the Animations section's order is: the two switches, the launch, docking, undocking and splashdown buttons, then Cat, Dinosaur, Octopus, Lunar Eclipse, Solar Eclipse and UFO (NET-6).
- 4.6.60 (released): a UFO and a cat riding a comet visit the map at random, with the octopus and the dinosaur: a visit in four each (UI-90). a visible ISS pass starting within 10 minutes or under way is drawn on the map as its path, without selecting the ISS (UI-89).
- 4.6.59 (released): fixes 4.6.58 aborting ("A stack overflow in task loopTask") when a launch countdown opened or ended: the main task's 8 KB stack held 7.7 KB at boot, and draw_hud kept 12 alerts (1.5 KB) on it; they are now in PSRAM (peak 6.5 KB measured over the countdown, T-0, every page and card, and all animations). the launch countdown's digits crossfade when they change, instead of dropping in (UI-76c). a picture asked for by opening a card (Sun, Moon, Earth, the all-sky camera) goes to the front of the network queue, so it no longer waits 15 to 20 s behind background refreshes after a boot (UI-59), and the octopus comes in and goes out by a random edge or corner (UI-85), and the status bar's clock fades out and in when the minute changes, and a new alert crossfades with the old (UI-88), and the ISS and Tiangong pass search (4 to 6 s at boot) stops when a picture is waiting and starts over after it. the full Moon alert card's bottom padding clears its Image button (UI-48d).
- 4.6.58 (released): the dinosaur's walk draws faster (about 20 to 26 fps): its backdrop is a plain opaque object that draws the screen snapshot, as the rocket's, so LVGL no longer redraws the whole sky page under it every refresh (PERF-9, UI-85). the capsule in the docking and undocking animations moves in quarter-pixel steps (four prerendered copies), so its slow approach and departure no longer jerk a pixel at a time (UI-69q). the dinosaur's hunting walks are three in four of its walks, up from one in three (UI-85c). the launch, undocking, docking and splashdown animations run faster (about 20 to 27 fps for a launch): a smoke disc's dirty area goes straight to the display (lv_inv_area), skipping lv_obj_invalidate_area's walk up the object tree, which cost 1.4 ms a call (PERF-9). the full Moon alert (Harvest Moon, Hunter's Moon, Blue Moon, Blood Moon, Wolf Moon...) opens a card with when it is full and what the name means, with an Image button for the Moon picture (UI-48c, UI-48d). the Last Animation FPS reading is in the web page's Animations box (was System; PERF-17). on the launch countdown a digit that changes drops in from above with a small bounce while the old one fades out under it (UI-76c). the octopus paints faster (about 28 to 22 ms a frame): floor and ceil are single FPU instructions, and the arm radii (a pow call) are worked out once a frame instead of five times. the Sun, Moon and planets rise out of the rim of the sky disc and sink into it, drawn partly as they come into view, instead of appearing whole at the rim and vanishing at the horizon (UI-6b). a launch pad's long country name is shortened instead of cut off: "Xichang Satellite Launch Center, People's Republic of China" showed as "... People's Republic o" and now reads "..., China" (UI-54).
- 4.6.57 (released): a failed ISS or Tiangong download that SatNOGS has filled in is no longer shown as a warning (logged only; DATA-13). a data warning or error on the status line (a CelesTrak download that failed, stale orbital data) has an icon (a triangle for a warning, a circle for an error) and a tap on it opens a details card: the full text, when the last good download was and what the failure means (UI-41o).
- 4.6.56 (released): a launch's list is also read just before the 90-minute window opens (at 85 min before T-0), and a list loaded from flash is read again by the same schedule from the time it was saved, so a launch that slipped since the last list no longer opens a countdown on its old time (UI-76). an alert's details card taller than the sky view (the re-entries list) is cut to the view and scrolls with a finger drag (UI-74).
- 4.6.55 (released): the T- clock is centred between the rocket line and the GO/HOLD line (UI-80). the launch countdown's GO/HOLD and Liftoff lines sit higher (y 252 and 278, were 266 and 298) so the QR code no longer touches the Liftoff time (UI-80).
- 4.6.54 (released): internal changes only.
- 4.6.53 (released): Auto Close switch on the Display tab, web and Home Assistant (UI-72a). the Poker Flat picture is asked for every 10 s (the camera's own rate; was 2 min) and stays up when the screen is untouched for a minute (UI-75). the list's text is 2 pt larger (UI-10e). a launch's countdown in the list spans the EL and HEIGHT columns (UI-10f). swipe the alert on the status line left or right to see the next or previous alert (UI-41m). The picture viewer says when it waits for another download or for memory (UI-41n).
- 4.6.52 (released): the On this day card shows a picture of the event it is about, downloaded when the card opens (Wikimedia Commons, public domain; UI-77b); downloads no longer stop part-way when internal RAM runs low (Poker Flat's picture: "read failed after 15887 bytes"): the network and astronomy tasks' stacks are smaller (they used 6 KB of 20 and 2 KB of 8), leaving 11 KB more internal RAM for the AES hardware's buffers (NET-16b); the mem command shows internal RAM and each task's stack use. The Earth picture no longer fails with "out of memory": the Planets tab's two 176 KB buffers are given back when the picture viewer closes, and the JPEG buffer falls back to 640 or 512 KB when PSRAM is short (NET-16c).
- 4.6.51 (released): internal changes only.
- 4.6.50 (released): the eclipse view (UI-87): a full-screen picture of an eclipse as it really is now, from the same Sun/Moon/shadow geometry the eclipse alerts use, with a world map of where it is happening (coastlines from Natural Earth, public domain; the Moon's shadow path for a solar eclipse; where the Moon is overhead and who can see it for a lunar one; you marked), your distance from it, and a timeline of first contact, maximum and last contact. Solar: the Sun and the Moon's black disc as seen from here, the corona at totality, the ring of fire at annularity. Lunar: a picture of the full Moon (NASA SVS Dial-A-Moon, public domain, built in: an eclipse is always at full Moon, whatever today's phase) with the Earth's umbra and penumbra over it. Two web-page-only buttons (not in the API or Home Assistant), Play Solar Eclipse Animation and Play Lunar Eclipse Animation, replay the next eclipse seen from here in 30 s (an example total, annular or lunar one when none is coming); debug command "eclipse solar|annular|lunar|close". A total lunar eclipse is a Blood Moon: the full Moon alert and the eclipse alert say so, also when it cannot be seen from here (UI-48b).
- 4.6.49 (released): the N, E, S and W letters on the map are in the normal text colour, not the dim label colour, so they are easier to tell apart (UI-15b). The log line for a display frame start put right says what was going on: the reason (odd count, position off), the vsync gap, the last flash write (when, size, how long it took, how many so far), whether an HTTP download and the JPEG decoder were running, an animation, the free memory (PERF-16b).
- 4.6.48 (released): the planet details card shows the planet's own photo (as the Planets strip does), not a drawn icon; Saturn's is its photo with the rings (UI-40c). swipe left or right on the Alaska tab to switch between Poker Flat's all-sky camera and the NOAA region picture (UI-86b). the compass calibration no longer fills its ring while the display sits still: the noise of a still unit (a range of ~30 counts) made the circle fit return some centre and the sectors about it filled (80-95% at rest, and the run ended "100%" with a calibration made of noise). A sector counts only when the samples form a ring of 60 counts radius or more and lie within 40% of that radius from it, and a run whose X and Y ranges are under 120 counts fails and keeps the old calibration (HW-9d).
- 4.6.47 (released): the octopus visit needs 2 x 450 KB of PSRAM (the backdrop and the composite): with less free it is skipped quietly (a debug line) instead of two warnings ("no memory for the composite", LVGL "Failed to allocate 460800 bytes") (UI-85). A refused visit is retried at the next visit time, not every second (it logged two warnings a second). The "mem" debug command (and a line every 10 min) logs PSRAM and internal RAM (total, free, largest block, lowest ever) and what the vectors and named buffers (json_buf, img_work, fit_acc, jpg_buf, img_px) hold, and "other" (PERF-20). The picture decoder's two big buffers (768 KB JPEG, 759 KB sums) are no longer kept: they are taken for a picture job and freed when the net task has nothing queued, giving back 1.5 MB of PSRAM between downloads (PERF-20b).
- 4.6.46 (released): the time of the last re-entries download is kept across a reboot (with the 403 hold), so a unit that is flashed or restarted several times does not ask CelesTrak for the same list each time and get HTTP 403 (DATA-12b). every distance in a fixed text follows the Distances in Miles setting: the Earth picture's "Seen from 35,786 km", the planet cards' stories, the fact cards (Mars's 22 km volcano, Neptune's winds, the Sun's width, the Moon's distance) and the history line of the Tunguska blast (UI-29b). on the Planets tab the latest Earth picture is downloaded in the background while another planet shows, and the caption sits 4 px lower under the picture, the source line with it, and each chip's name sits 4 px lower under its icon (the chips are 66 px high) (UI-86a, UI-59b). swipe left or right on the Planets tab to step to the next or the previous planet; the touch is read every 16 ms (was 50) (UI-86). every launch and space event (docking, undocking...) card has a QR code to its webcast, or else its info page (a launch's links come from its own Launch Library reply, two calls per list refresh at most and none inside a launch's dense polling window; the countdown shows the code whenever there is a link, the LIVE pill only while live); no link, no QR code (UI-80c). the HTTP client's receive buffer is sized to the largest free internal block (8, 4 or 2 KB), so a download no longer fails "cut short" on a unit with little free internal RAM (NET-16). the web page has a Location section: latitude, longitude, magnetic declination, heading, compass offset and reverse, Calibrate Compass, Heading Source and Location Source; the rest of Location & Sky is now called Sky; GPS Satellites, GPS Altitude and Time Zone are in Location, Orbital Data Age and the Satellites and Starlink Tracked counts in Satellites, the Launch Animation and Octopus Visits switches in Animations (NET-6). the map ignores a compass change under 5 degrees (was 3) (UI-15a). the almanac's Moon picture is cleared and not drawn until the time is known (its buffer held garbage: a corrupt moon on a unit with no time) (UI-20). the data status says "retrying in a moment" when the retry is due, not "1m". the DNS check logs every minute and why it skipped (NET-15). A DNS server that answers REFUSED (unit B's DHCP gave 192.168.0.14, which refused every name, so there was no time and no download) is swapped with the backup 1.1.1.1 when a connect failed or the clock is still unset a minute on (NET-15). no network call before Wi-Fi is up: SNTP is now stopped right after its own set-up (it had asked for the time and failed, then backed off, before the old stop ran) (NET-8)
- 4.6.45 (released): the unit checks its DNS servers on connect and each minute, logs them, uses the gateway when DHCP gave none and 1.1.1.1 as a backup: one unit could not resolve celestrak.org or NOAA's host and its orbital data and space weather stood still (NET-15). the map follows the compass calmly: a change under 3 degrees is ignored, at most one redraw in 1.5 s, none while a finger is on the screen (a press on the Settings button made the map redraw and the touch was missed) (UI-15a). Settings > Location is ordered Coordinates, Latitude, Longitude, Heading, Offset (a plus-minus icon), Compass (Calibrate); the offset field is enabled only with a compass connected (HW-9c, UI-16). the compass's SDA and SCL pins are found at run time (among GPIO 1, 2, 40 and 41, only pins that show an external pull-up are ever driven) and its I2C bus is made at run time with ESP-IDF's own driver (HW-9c). a launch past its time shows "Falcon 9 launched - Vandenberg SFB" in the alert line (for up to 15 min, until Launch Library says Success) instead of "launches in 0s", and not at all when its time was never confirmed (Hold, TBD, TBC) (UI-54). the Firmware entity no longer says UPDATE AVAILABLE when the published release is older than (or the same as) the installed one (UI-68). the launch countdown's webcast QR code is centred between the liftoff line and "Tap to close", the badge is a small LIVE pill at the top right (UI-80). the octopus is painted by a small rasteriser of its own instead of LVGL's line and arc drawing, which cost 192 ms a frame on the unit: painting is 61 ms, and it is drawn at 75% size (on the unit a refresh of it is ~27 ms and painting ~45 ms; the 4.5 fps was the 150 ms fallback timer waking each step, because a step skipped by the throttle invalidated nothing, so no refresh came: the 20 ms timer is the clock now, up to ~14 fps). Each visit morphs into ONE thing picked at random (a lionfish, a banded sea snake or the ISS) and is 10 s (UI-85).
- 4.6.44 (released): the boot logo has the shooting star too, as the About page's has (UI-67a); the "Heading from compass" note shows on the Location tab only (UI-16c); the octopus is painted off-screen and blitted, so it no longer tears (UI-85). a mimic octopus visits the map 2-3 times an hour: it says something, imitates a lionfish or a sea snake, then the ISS, squirts ink and jets off; an Octopus Visits switch and a Play Octopus Animation button on the web page and in HA (UI-85). the Wi-Fi status page's network name is read from a held copy of the station/AP entry: ESPHome 2026.9 returns it by value and the name is a reference into it, which dangled and showed fragments of the label's own buffer (reported by the f1-tracker session; NET-2c). the compass calibration run ends as soon as the ring is full (35 of 36 sectors seen and 40 samples); it no longer also waits for a net full turn in one direction, which turning back and forth never reached, so the run sat at 100% asking for more turning until the 60 s ran out (HW-9b). The calibration ring and the Find arrow no longer redraw the sky map under them on every compass sample: the page is hidden under those screens as under the picture viewer, so the ring and the arrow keep up with the turning (PERF-22). The calibration percentage stays centred in the ring as it grows from 0% to 100% (HW-9b). The heading field on the Settings Location tab follows the compass live while the compass owns it (UI-16c). Compass wiring diagram in docs/wiring_compass.svg (HW-9).
- 4.6.43 (released): docking animation: at the time of a Launch Library docking at the ISS the capsule comes in from the top, slowing, braking puffs at its nose, and docks at the forward port with a burst as the hooks close (UI-69p; Play Docking Animation button in the web Animations group and HA); a docking or undocking within the hour has its list fetched every 20 min, so the scene plays at the time last given; a launch's list is fetched every 5 min from 30 min before to 10 min after T-0 (a Starlink T-0 moved 22 min inside its window was missed at 10-min polling; UI-76), and the T-0 scene does not play on a Hold or an unconfirmed (TBD) time; a space event's details card (a press conference, a docking...) carries a QR code to its webcast, centred under the text (UI-80b).
- 4.6.42 (released): the built-in time zone is Alaska on every build (with none set, ESPHome baked in the build machine's zone: UTC on GitHub's builds, Alaska on a local one, so "Auto (from HA)" differed between the two before Home Assistant's first sync; UI-70); the GPS edge counter of HW-8a runs (its interrupt was never installed: the debug page showed "?" edges/s and the baud auto-detect saw only UART bytes); the element downloads wait for the clock (a 1970 "loaded" stamp made every CelesTrak group due again 5 min later, inside its 2 h window: 403 and a 2 h hold, again at the next boot); a failed internet install no longer leaves the data task deaf to the jobs that were queued at the time (their ARCH-4 bits stayed set: satellite and ISS positions stopped updating until a reboot); the satellite pass keeps its seen-id sets in PSRAM, reserved once (three hash maps in internal RAM, up to ~20 KB during the GEO download, with ~20 KB free); the List drops the rows of a layer that is switched off (they stayed, frozen, pointing into a cleared list); no Sun or Moon on the map, and no alerts, before the clock is set (they sat at their 1970-01-01 places); the firmware check or install stops a download in progress and only one request waits at a time (NET-14: an Install tapped during a Starlink download opened a second TLS session and failed); a launch, undocking or splashdown at T-0 in the first seconds after boot plays once the pictures are drawn (it was marked played and skipped); a `reentry` debug command before the map exists is refused, and a second fireball no longer leaves the first one's 40 ms timer running; the update card's version search frees its 4 KB buffer; tools/mkbl.py refuses to write when the git source block is not found; tracker-common v0.4.5 (the checkout the host tests use); closing the picture viewer shows what the map wants shown now, not what it showed when the viewer opened (the alert icon came back doubled after a long view spanning a glyph-to-picture change; a scrub that timed out under the viewer had its panel back with scrubbing off).
- 4.6.41 (released): touch a planet's, the Sun's or the Moon's picture for its fact card: when it was found and by whom, what it is named for, and some facts, for all nine planets, the Sun and the Moon (UI-84); the Planets tab's picture and captions sit centred between the buttons and the strip, Mars, Jupiter and Saturn are larger, the Blue Marble shows its whole disc as large as the GOES picture, and the strip has photos of Mercury, Venus, Mars and Jupiter (Saturn keeps its drawn icon); Tonight's phase has a larger hit zone (its label too); the viewer's UAF tab is named Alaska and has a strip of two chips with a gap, Poker Flat's all-sky camera and NOAA's picture of the region (the Globe | region buttons on the Earth tab, hard to hit, are gone); the card's Image and Find buttons have a larger hit zone; the List page has its STR, PL and CON rows on first load (it is rebuilt when it opens, when the stars first show and when a planet rises or sets); no "Quadrantids peak today" alert while the clock is not set yet; a re-entry's fireball plays for up to 15 minutes after its estimate (it was 2), and not under the picture viewer, with a debug command to play one (reentry); the dinosaur button has an icon and sets Last Animation FPS; every top-row Cancel, Save and Close button starts at y=10 on all screens.
- 4.6.40 (released): every button in a screen's top row starts at y=10 (their tops sat on the panel's edge); the Moon picture shows again (NASA now names it with an http:// address, which was refused as "NASA sent no picture"; the same address over https is used); the web page has an Animations section with the Play ... Animation buttons, now including the dinosaur; touching the logo on the About page makes a dinosaur walk across the screen (UI-83); the Earth tab shows its picture as it arrives, over the Blue Marble; the picture viewer's tab row is 4 px lower; the loading screen appears sooner (the boot log is 45 lines, not 600: PERF-23); the launch smoke trail has no gap where a slow frame crossed (the map's first draw); the Earth tab shows the Blue Marble until its first picture is in, its progress in the caption, and every picture of the Planets tab is made at its size (nothing scaled on the device); the screen no longer freezes for ~1 s every 10 s at night with an aurora forecast, and the picture viewer redraws in ~10 ms instead of ~1 s (the aurora glow is a picture; the map is hidden under the viewer; PERF-21/22), with screen-drawing numbers and debug commands over the network (PERF-19/20); no meteor radiant (the Quadrantids) on the first map before the clock is set; Uranus, Neptune and Pluto are in the Planets strip, as pictures only (UI-59b); the web page's logo tooltip shows "Sky Tracker <version>" instead of the web UI's own 3.0.0 (tracker-common v0.4.4); the picture viewer's tabs are Sun, Moon, Planets and UAF; Planets shows Earth, Mercury, Venus, Mars, Jupiter and Saturn with a strip to switch between them (UI-59b); the console log runs at 230400 baud (a log line at 115200 held the calling task ~9 ms: screens stalled while they logged); the Auto Brightness switch is tracker-common's (v0.4.3, identical); the splashdown's canopies settle as rounded heaps, not flat sheets (UI-69m); no fixed time zone in the firmware (the board package's UTC had overridden Home Assistant's), and the time zone picker defaults to Alaska (UI-70); the board setup (panel, touch, backlight at 30 kHz, Wi-Fi, time, safe mode, the three install paths on one card, the Backlight number) is tracker-common's v0.4.2 package, with our own memory and network settings kept and no BLE; the console log is on UART0; page and section titles are in sentence case ("About", "This device", "Display", "List", "Sky Tracker", "Launch countdown"), not all capitals; re-entry uncertainty is written with the plus-minus sign instead of "+/-" (UI-74); the update card is tracker-common's (v0.3.0), shared with f1-tracker; the web page patch (tab icon, header badge, logo link) is tracker-common's and runs when the page is served, not at build time; the panel soft reset (HW-7) and the Wi-Fi status page logic (NET-2b; also fixes the offline timer for even clock ticks) are tracker-common's; the Sun maths and the About text are tracker-common's too; the JPEG and PNG decoders are tracker-common's (shared with f1-tracker), with one shared work buffer (8 KB less internal RAM); the picture viewer's All-sky tab is named UAF; each re-entry on its card shows the launch year (UI-74); the update prompt's release notes use the 16 px font (they were blurry at 12 px).
- 4.6.39 (released): the constellation figures and the highlight are drawn above the rings and cross lines (UI-46d).
- 4.6.38 (released): touching a constellation's figure on the map shows its details (UI-46c).
- 4.6.37 (installed): the object a star, deep-sky, radiant or constellation card is for is lit on the map: a ring, or the constellation's whole figure in gold (UI-50b, UI-46b). the list has a Close button and scrolls in a box under the title row, never under Close (UI-10c); the row lines no longer go missing in patches as cells change (UI-10d). the list shows the named stars and the major constellations above the horizon, and a tap opens their cards (UI-10b). the firmware check no longer fails with "sock < 0" or "esp-aes: Failed to allocate memory" when the data task is on the network: it drops its kept connection and waits while the check runs (NET-14). A new Moon is drawn under the Sun's halo instead of in front of it (UI-6a).
- 4.6.36 (queued): a tap on a row of the list opens that object's details card on the map (UI-10); built with ESPHome 2026.9.1. The launch, undocking and splashdown animations draw over a snapshot of the screen: 21 / 31 / 27 fps on the unit (were 15 / 28 / 18) (UI-69o). Splashdown chutes flutter and are let go, deflate and settle on the sea (UI-69m). Last Animation FPS sensor (PERF-17). The launch animation runs until its smoke has cleared (UI-69). Fixes a crash (abort) when the list was built: its rows now live in persistent PSRAM buffers (FAIL-13).
- 4.6.35 (queued): all firmware installs (GitHub, web upload, microSD) share one card with a progress bar and no percentage (UI-12). An install page at akcoder.github.io/sky-tracker, flashing over USB from the browser.
- 4.6.34 (installed): the microSD card update looks for sky-tracker-esp32s3.ota.bin, the release's own file name, instead of sky_tracker_firmware_<version>.bin; the version shown is read from the image's app descriptor, where the build now stores fw_version (older images: from the project text inside) (UI-66). The list page scrolls instead of stopping at 18 rows with "+ N more" (UI-10).
- 4.6.33 (queued): a re-entry plays as a random fireball across the sky view when its estimated time comes (UI-79). The countdown's "WEBCAST LIVE" shows a QR code to the webcast (UI-80). The web UI's logo links to the GitHub page (NET-1). HA: the satellite counts show as whole numbers, not "18.0", and Data Status no longer changes every minute. The Firmware entity has an icon. Re-entry cards say "+/-" (was a box), and cards with no button no longer leave space for one.
- 4.6.32: every glyph checked: "~" (the re-entry times, "in ~5h") was missing from the fonts and drew as a box; added. Text from the feeds (launch, pad, event, comet names) is folded to what the fonts hold (UI-78). The update prompt shows the release notes (UI-68c).
- 4.6.31: the picture viewer's < and > buttons (the picture before, earlier frames) are gone; the latest picture only (UI-59c). Frees a 259 KB picture buffer. New: space weather alerts from NOAA (UI-73), re-entry alerts (UI-74), the UAF Poker Flat all-sky camera as a picture tab and from the aurora cards (UI-75), a full-screen launch countdown from T-10 min (UI-76), and "On this day" in space history (UI-77). The Alerts tab gains Space wx, This day, Re-entry and Countdown.
- 4.6.30: the display can no longer stay shifted 10 rows with noise: the frame-start bug in the display driver is put right every frame (PERF-16; Display Resyncs counts it). Lighter on the PSRAM bus the panel refills from (PERF-15a): the astro task works in small pieces with rests, and a streaming picture redraws only its new rows. Last Crash shows the firmware and when (FAIL-10a; older records are dropped).
- 4.6.29: the web page has an Alerts section with all the alert switches (NET-6a). Comets moves under Stations in the Alerts tab (UI-41j). A shooting star crosses the About page's logo now and then, burning out at the end (UI-67a). The Sun, Moon, Earth and region pictures appear top down as they download, already round-edged, over the picture before (UI-59f).
- 4.6.28: The map no longer stalls after the boot launch or every few seconds: the alignment, eclipse and Milky Way work runs on the other core (PERF-15). Alerts tab in two columns, sky and spaceflight (UI-41j); new Solar switch for solar eclipses, solstices and equinoxes (UI-41k).
- 4.6.27: the screen lights at power-on with the boot screen (~2.4 s, was ~6.6 s): the backlight is switched on as the boot screen is drawn (BOOT-2). Start-up ends ~4 s sooner and Wi-Fi connects sooner: the satellite markers are made after start-up, a few at a time (BOOT-3). Two-line alerts clear the sky disc: the text sits 4 px higher with its lines 3 px closer, and the disc is 4 px lower (UI-41i).
- 4.6.26: after a minute untouched, any open screen closes and the map returns (UI-72). At power-on the boot screen shows the logo and "Loading" before the slow start-up, then the Wi-Fi status (BOOT-2). The screen comes up ~2.7 s sooner: the animation pictures are drawn after the display starts, 10 ms at a time, and the boot launch plays when they are ready (UI-69n). A tap on an alert's icon opens the alert too (the picture icon took the tap). The splashdown's sea rises into view, and each splashdown lands in its own spot with its own sway and chute drift (UI-69m).
- 4.6.25 (installed): pictures work again (the Sun, Moon, Earth and planet photos failed in 4.6.22-4.6.24: the orbital lists were reserved at their caps before the picture buffers and left 0.2 MB of PSRAM; the buffers are now taken first and the lists sized to what they hold, FAIL-12b). A splashdown animation: a capsule on four parachutes comes down to the ocean, splashes and bobs (UI-69m), with a Play Splashdown Animation button and a Splashdowns alert switch (UI-41h). The details card of a launch, splashdown or docking alert shows the country's flag after its title (UI-54d). The whole header left of the counts is the alert's tap zone (UI-41d). The launch card's distance follows Miles.
- 4.6.24 (installed): the settings header names the open tab (DISPLAY, LOCATION, CELESTIAL, SATELLITES, ALERTS) instead of SETTINGS (UI-16a). Settings icons clear their labels: on Display and Location the icon column is at x 140 (was 128), on Celestial, Satellites and Alerts the left icons at 130 and switches at 156 (were 122 and 150). Every progress bar uses the same colours (UI-71; the picture loader's was orange). A Comets alert switch (UI-41g): the visible-comet alert follows it instead of Sky events. A Lunar alert switch (Settings > Alerts and Home Assistant): the full Moon, the Moon near a planet or bright star, and lunar eclipses now follow it instead of Sky events (UI-41f). "Launches" reads "Launch".
- 4.6.23 (installed): Settings tabs are icons only, with a fifth, Alerts (bell-ring): Aurora, Planets and Sky events moved there from Celestial, plus new Space station, Launch and Docking alert switches (UI-41e). A Space stations switch on the Satellites tab shows or hides the ISS and Tiangong (UI-52b). Each new switch is also a Home Assistant switch.
- 4.6.22 (installed over USB to end a 4.6.21 boot loop): fixes a crash (abort) when satellite lists downloaded while layers were switched: downloads freed and reallocated lists of up to 1 MB until PSRAM was in pieces too small for the next one. The lists are now reserved once at start and refilled in place (FAIL-12). Crash records survive (their flash sector moved off the launch list's, which overwrote them) and the Last Crash sensor carries the backtrace (FAIL-10).
- 4.6.21 (installed): alerts change once a minute (were every 6 s); no aurora alert for a faint one (Kp under 3.5) unless NOAA's nowcast says likely (UI-38b); a changed status line is drawn just after the panel's scan has passed it, so it no longer tears (PERF-14).
- 4.6.20 (installed): a rocket launches across the boot screen (UI-69k). Settings gains a Satellites tab (LEO cone, LEO, Starlink, MEO, GEO, Debris, Sat Trails moved from Celestial), tabs with the icon above the text (UI-16a). A tap on an alert opens its details (UI-41d): the card of its object (ISS or Tiangong overhead, planet, comet, meteor shower, Moon), or a details card for launches, space events, passes to come, aurora, solar wind, alignments, eclipses and seasons. Alert icons centred on the whole text, one or two lines (UI-41c mode 2). The internet update screen's bar and percentage move during the download (UI-68b); installs started from the web page or HA show that screen too.
- 4.6.19 (installed): the ground cloud fades from 15% of the climb and is gone by 35% (was 25% / 70%), so the animation doesn't bog down early (UI-69j).
- 4.6.18: fixes a boot loop. The rocket and capsule pictures are drawn at boot (~5 s, 4x4 supersampled, code from PSRAM) without feeding the task watchdog; the device reset 13 s into every boot, so 4.6.17 never got past setup (display dark, safe mode). The drawing loops now feed it each row (FAIL-11).
- 4.6.17 (boot loop, withdrawn): the launch and undocking smoke is one full-screen object that draws its discs itself (UI-69i), instead of ~40 objects resized and moved each frame. 4.6.16's log: 4.6 fps, ~4.7 ms per lv_obj_set_size and ~4.8 ms per set_pos even with the 32 KB cache; a changed disc now only invalidates its old and new areas.
- 4.6.16: 32 KB instruction cache (PERF-13). 4.6.15's probes: a cache-resident CPU loop ran at the same speed during the launch animation as before it (5.4 ms), but a PSRAM read cost ~0.7-1 us per cache line and one smoke update's lv_obj_set_size ~5 ms: LVGL's code, run from PSRAM (PERF-10), keeps missing the 16 KB instruction cache while the panel scanout holds the bus.
- 4.6.15: the planet picture is always the photo (Photo | Drawn removed; the drawing stays only as a fallback with no photo); a "Tonight's phase" switch at the lower right of Mercury, Venus and Mars turns the phase shading on or off (UI-61g). Alert icons are centred on the first line of their text, measured from the fonts' glyphs (UI-41c; they sat 2 px above the text box, high on some glyphs and low on others). 4.6.14's profile: frame() ~126 ms a call, ~12 ms per smoke update; the log now splits a smoke update into its LVGL calls and times a fixed CPU loop and a PSRAM read before and during the animation (UI-69h), to tell a slow LVGL path from a starved core or PSRAM bus. The rocket's angle is only set again after 1.5 degrees.
- 4.6.14 (installed): 4.6.13's frame profile of the launch animation: 3.7 fps; per frame the animation's own code took 95 ms (max 334), the refresh 87 ms more (flush only 5 ms), and the rest of the loop 97 ms, which includes the 40 ms fallback timer running the animation again. The profile now splits frame() into the rocket image, the puffs and the ground cloud and counts smoke updates and fallback frames; the fallback waits 150 ms; hidden smoke discs start at size 0 off screen (LVGL's default square at 0,0 was redrawn every time one was hidden again, over the title and alert text) and are not hidden twice.
- 4.6.13 (installed): planet photos with a phase (Venus as a crescent) no longer show a thin unlit arc around the dark side: the photo's soft rim reached past the disc the shading found, and was left bright (UI-61f). The Wi-Fi status page names the network it is trying (saved in flash, NET-2c; the public build showed its placeholder "your Wi-Fi network"). ISS undocking animation (UI-69f) and a Play Undocking Animation button. Each animation now logs where a frame's time goes (UI-69g): the opaque smoke of 4.6.12 did not help, still 3.4-3.6 fps, and the same with the Milky Way and stars switched off, so the map is not the cost. A long mission name in the animation banner wrapped to two lines and spilled over the border: the banner now grows upward to hold two lines (dots after that).
- 4.6.12 (released): the unit's own frame log on 4.6.11 showed 3-5 fps during the launch animation (longest gap 600+ ms), worst while the ground cloud shows: translucent smoke makes LVGL blend against the PSRAM side (PERF-9). Smoke is now opaque discs, their colour pre-mixed with the background under each one (UI-69e); the soft smoke images of 4.6.11 are gone.
- 4.6.11 (installed): the launch animation was still jerky on the unit. Smoke is now soft round images made at boot (a plain image blend, no anti-aliased circle masks), the ground cloud has 6 billows (was 12) and the trail 32 puffs (was 48); host render time per frame down about 30%, the largest frame's redraw down 37%. Firmware update checks are logged: the manifest URL at DEBUG and the answer at INFO (NET-13a; ESPHome's own update check logged nothing). The unit logs the frame rate after each animation ("animation: N frames in T ms (F fps), longest gap G ms") to tune from.
- 4.6.10 (installed): the launch's ground cloud is 12 round billows rolling out sideways from the pad, the inner ones warm-lit, then drifting and thinning (UI-69; was three widening rounded bars). Upgrade Check button in the web UI and HA (UI-68b). Satellite and sky updates pause while the launch animation plays (UI-69b). The rocket's flame flickers through five shapes (length, width, lean) with a white-hot core (UI-69c; was two lengths swapped every 80 ms). README animation re-recorded at 30 fps.
- 4.6.9 (installed): smoother launch animation (UI-69a): positions are set at the start of every display refresh (16 ms) instead of on a 33 ms timer that beat against it, and the smoke puffs grow and fade in 0.18 s steps so only a few change per frame (host test: 6% of the screen redrawn per frame, was 36% with whole-screen frames when the 32 dirty-area limit overflowed).
- 4.6.8 (installed): every HTTP request is logged with its URL at DEBUG ("launches: GET https://ll.thespacedevs.com/..."), and the URL is added to each failure line (NET-13).
- 4.6.7 (installed): releases carry the manifest and the .ota/.factory .bin files with checksums, no longer the 33 MB .elf (also left off GitHub Pages); the .elf stays in the build's artifact for 90 days, for decoding crashes. The Settings button Updates is now Upgrade Check (206,440 150x34; the error line beside it is 182 wide). Time zone picker at the top of Settings > Display, also a Time Zone select in HA and the web page (UI-70). Launch alerts from 3 days ahead, the next three (UI-54; was: a nearby launch from 24 h, any launch in its last hour). Space event alerts: dockings, undockings, spacecraft releases, EVAs from Launch Library 2's events, within 3 days, exact times only, up to two (UI-54c).
- From 4.6.6 on, Dan's unit is updated only through GitHub releases: a change is committed, a release is published, the Firmware workflow builds the public sky-tracker.yaml, and the unit installs it from the manifest (the update icon, or HA's update entity). The unit then runs the public build: Wi-Fi from flash (saved by the dev build), no API encryption (HA's ESPHome entry is confirmed once without a key), name sky-tracker-9cad68 (MAC suffix), time zone from Home Assistant (2026.3+; UTC until HA connects). The ESPHome Builder is no longer used to install.
- 4.6.6 (installed): the update progress screen says just "Keep the power on" ("it restarts by itself" removed). An older release is never offered (UI-68). A newer one no longer opens a prompt over the screen: an amber download icon appears beside the gear, and tapping it shows the prompt (UI-68a). ESPHome's update entity calls any version difference "available", so 4.6.5 offered the GitHub 4.6.3, it was accepted, and the public build (no Wi-Fi, no API key) replaced the dev build.
- 4.6.5 (installed): all mbedTLS memory from PSRAM (CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC). 4.6.4's malloc route still left the update check failing with -0x7F00 (UI-68).
- 4.6.4 (installed): mbedTLS through malloc (CONFIG_MBEDTLS_DEFAULT_MEM_ALLOC), meant to let the update check's TLS buffers come from PSRAM; it still failed (fixed in 4.6.5). Launch animation at T-0 (UI-69, Launch Animation switch, Play Launch Animation button). The launch list is kept in flash so reboots don't empty it or use up Launch Library's free calls (UI-54a); RocketLaunch.Live fills in when Launch Library refuses (UI-54b). The public build's improv_serial id is improv_usb ("improv" clashed with a C++ namespace and failed the GitHub build).
- 4.6.3 (installed): the microSD card is checked once at boot, before the panel is set up, instead of every 5 s (UI-66): the checks were being read by the panel's init interface (same two pins) and turned the screen red. The first internet update check waits 3 min after boot (UI-68): at boot it ran out of memory for a second TLS connection.
- 4.6.2 (installed, test): microSD checks switched off; the screen stays normal, which confirmed the cause.
- 4.6.1 (installed): held the panel CS (39) high during card checks; the screen still turned red.
- 4.6.0 (installed): the C++ is the sky_tracker external component (repo github.com/akcoder/sky-tracker); internet updates (update entity on GitHub Pages, http_request OTA, Settings > Updates, an offer when the hourly check finds a release, UI-68); Made for ESPHome (ids everywhere, project name/version, improv, dashboard_import in the public build); includes the 4.5.38 changes below.
- 4.5.38 (installed as part of 4.6.0): a detailed logo, 200 px, with "Sky Tracker" on the boot page (UI-65, NET-2b). About page from Settings: version, "by Dan Morphis", build date, device details and data credits (UI-67). Firmware updates from a microSD card: put sky_tracker_firmware_<version>.bin on the card; the device asks Update / Not now and installs it (UI-66). The card runs in SD 1-bit mode so the GPS keeps GPIO42. Icons on every row of the Display and Location settings tabs, as on Celestial (UI-16a). New code lives in sky_extra.cpp and C++ is built with -mtext-section-literals (BUILD-7): main.cpp had outgrown l32r's reach to its literal pool.
- 4.5.37 (installed): the Sun picture is GOES-19 SUVI 30.4 nm again (chosen from a side-by-side of SUVI's six bands, SOHO EIT's four, SDO and LASCO): NOAA's frame list, the 1280 px PNG box-filtered to 360 px, a new frame every 4 minutes. Dark frames (GOES in Earth's shadow around the equinoxes) are skipped by size or darkness and the last good frame stays, captioned "GOES in Earth's shadow"; < steps back through the list's last hour (UI-59).
- 4.5.36 (installed): Wi-Fi and lwIP buffers back in PSRAM (4.5.35 had moved them to internal RAM, which left ~20 KB free and the Earth download failed with "Failed to allocate memory"); the TCP window stays 16 KB (was 32 KB), halving the download bursts on the PSRAM bus (PERF-12).
- 4.5.35 (installed): display glitching. Wi-Fi and lwIP buffers moved to internal RAM and the TCP window cut to 16 KB, on the theory that downloads through PSRAM starve the panel's refills. Removed two heap walks added in 4.5.2x (picture buffers at boot, and on out of memory) that broke FAIL-9.
- 4.5.34 (installed): the C++ sources (sat_*.h, sgp4.h, sky_*.h) and the old rev-2 backups moved from the ESPHome config folder into esphome/sky-tracker/; the yaml's includes name them there (ESPHome still copies each to src/ by its bare name, so the build is unchanged). Only sky-tracker.yaml stays in the root.
- 4.5.33 (installed): fixed the Moon's < ("could not reach NASA") and the Sun's "image list: HTTP -1": when a server had closed the kept connection in the seconds since the last download, the next request on it read as status -1, which was not recognised as a dropped connection. Any reply without a valid status now counts as one: the connection is replaced and the request sent again at once (NET-12).
- 4.5.32 (installed): fixed the Sun "out of memory" and the display glitching that came with it. Each live picture kept three 253 KB buffers of its own (the download's, the one showing, the one before), so after the Moon, Earth and Alaska with their earlier frames PSRAM was down to ~50 KB. Now one work buffer serves every download and older frame, and one "picture before" buffer is shared by the live pictures (the latest of each is still kept): ~1.3 MB less at worst (UI-59e).
- 4.5.31 (installed): the Sun picture comes from SOHO's EIT at 30.4 nm (ESA/NASA, at L1, so never in Earth's shadow; ~70 KB JPEG, a new frame every few hours) instead of GOES SUVI; < fetches earlier frames from SOHO's daily folders (UI-59). Planet photos are stored at display size and decoded in the loop the moment the view opens: no job, no queue, no "Preparing" message (UI-61e). The Earth tab opens on the globe (UI-62a). Fixed "not a readable JPEG" on the Earth and Alaska pictures: a kept connection reused after a 404 misread the next reply; the connection is now dropped after any error reply, and a reply that is not a JPEG is retried once on a new connection (NET-12).
- 4.5.30 (installed): planet photos are built into the firmware (sky_photos.h, ~150 KB of JPEG): never downloaded, available offline; the flash photo store is gone (UI-61d). The Sun picture skips SUVI's dark frames (the satellite in Earth's shadow around the equinoxes, ~30 KB instead of ~1.1 MB) for the newest good one, captioned "GOES in Earth's shadow" (UI-59). < steps back a frame at a time on the Sun, Moon, Earth and region pictures, fetching the one before when it isn't held (Sun: NOAA's list; Moon: the hour before; Earth/region: 10 minutes before); > returns to the latest; the buttons are always there (UI-59d). The Earth and region pictures use NOAA's scan-time frame names, so their times are the scan times. One kept-alive HTTPS connection is reused while requests go to the same host (NET-12).
- 4.5.29 (installed): the download log splits connect time (DNS, TCP, TLS) from body speed. First readings: connect 2-9 s, body 46-60 KB/s (before 4.5.28: 15-27 KB/s overall) (NET-11).
- 4.5.28 (installed): faster downloads: a 32 KB TCP receive window (was 5.7 KB, which capped a download at ~57 KB/s over the ~100 ms round trip from Alaska), lwIP/Wi-Fi buffers allowed in PSRAM, 8 KB HTTP reads; a failed connect (e.g. a lost DNS answer) is retried once after a second; downloads of 50 KB or more log KB, seconds, KB/s and the time spent decoding (NET-11). NASA SDO was checked as a smaller Sun source but its "latest" images are 8 days old (an SDO outage), so the Sun stays on GOES SUVI.
- 4.5.27 (installed): rocket launches load again: Launch Library 2.3.0 replies nest 11 levels deep and ArduinoJson stops at 10 by default, so every reply was "unreadable"; the limit is now 24 (comets too) and the parse error is logged (UI-54).
- 4.5.26 (installed): fix "out of memory" on the Earth/region picture after a planet photo: the planets had their own 777 KB decode buffer and a 253 KB temporary picture, so after Mercury and the Moon no 777 KB block was left for Alaska. One decode buffer now serves all pictures, the planet decodes straight into place, and both big buffers are taken at start-up (PSRAM free and largest block logged; an out-of-memory picture logs both) (PERF).
- 4.5.25 (installed): planet photos are kept in flash after their first download: they open at once, offline and after a restart, and are never downloaded again (UI-61c). Two compile warnings fixed (the Sun picture URL buffer, the picture button).
- 4.5.24 (installed): the Milky Way drawn faintly under the stars, brighter where it is thicker and fading toward the horizon (UI-64). Comets: the few brightest (magnitude 6.5 or brighter, from JPL, checked daily) on the map with a head, a name and a tail pointing away from the Sun; a card (brightness, distances, perihelion, whether it returns) with Find; a list row; and a Sky Event alert when one is magnitude 6 or brighter, 10° up in a dark sky (UI-63). Switches Show Milky Way and Show Comets (Celestial tab and web). Sun picture URL buffer widened (a compile warning).
- 4.5.23: every duration reads the same way, units spaced: "45s", "12m", "1h 31m", "2d 4h" (UI-17a). Sun, Moon, Earth and region keep the picture before the latest; < and > at the bottom flip between them (UI-59c). The planets are NASA/ESA photos with tonight's phase shaded on (Mercury, Venus, Mars) and Jupiter's moon strip below; drawn as before when the photo cannot be had (UI-61a). A Photo | Drawn switch under the planet (like Globe | region) picks either; the choice is kept (UI-61b). Debug page headers are the size of the SKY TRACKER title (mono16, UI-27).
- 4.5.22: the picture button reads just "Image" (Find's size) and is on the planet cards too. The picture screen has tabs along the top (Sun, Moon, Earth, and the planet when opened from its card) with Close top right (UI-59b). New: the Earth from NOAA GOES-18 or GOES-19 GeoColor, whichever is nearer (UI-62), and the planets drawn on the device: phase, Saturn's rings at their tilt, Jupiter's belts and its four big moons where they are now (UI-61). The Earth tab has Globe / region (NOAA's sector for the observer, Alaska here; UI-62a). Pictures float on the page: black sky becomes the page colour and a soft round edge replaces the square (UI-62b).
- 4.5.21: "Moon image" on the Moon card: NASA Dial-A-Moon for the current hour (phase, libration, size, tilt; south-up in the southern hemisphere), decoded on the device by the ROM's TJpgDec (UI-60). Both pictures show download progress: a bar and "46% - 520 of 1124 KB" until the first picture, then "updating 26%" in the caption; stages "Finding the latest picture..." and "Unpacking the picture..." (UI-59a).
- 4.5.20: NOAA OVATION aurora nowcast (downloaded only after dark: every 75 min when quiet, every 15 min when aurora is in play, at once when a solar wind warning starts; UI-58a): the chance of visible aurora overhead and the most within 800 km (with its direction), a Sun-card line, a debug line, HA sensors Aurora Chance and Aurora Chance In View; after dark it can raise the aurora notice to "Aurora likely now - 35% overhead, 60% low N" (UI-58). "Sun image" on the Sun card opens a full-screen picture of the Sun from NOAA GOES SUVI (30.4 nm), decoded on the device from the 1280 px PNG with a box filter to 360 px (UI-59).
- 4.5.19: "Find" on every details card opens a pointing screen: an arrow that turns with the compass (or relative to the map's top without one), "Turn right 40°", "Look up 30°" (UI-57); 12 deep-sky objects on the star map with cards (UI-56); rocket launches from Launch Library 2: alerts for any launch in its last hour and for launches within 1,500 km a day ahead, list rows, a Next Launch sensor (UI-54); solar wind (Bz, speed) from NOAA's real-time feed: an early aurora warning, a Sun-card line, two sensors (UI-55); the ISS and Tiangong elements from SatNOGS while CelesTrak refuses (DATA-13). Full-Moon/Moon-conjunction/lunar-eclipse alerts use the full-Moon icon (4.5.15 had the new-Moon glyph by mistake).
- 4.5.18: debug screen in two pages at 16 px (UI-27): 1 System (IP, Wi-Fi, versions, uptime, memory, orbital data, reset and last crash), 2 GPS & compass (two newest NMEA lines) with a Calibrate compass button (disabled without a compass). Buttons, not page taps: Close top right on both pages, < Prev bottom left, Next > bottom right.
- 4.5.17: the debug page shows the IP address (UI-27).
- 4.5.16: compass calibration from the display: a Compass row on the Location tab (greyed out without a compass) opens a guided calibration screen, a ring of 36 sectors that fill as the display turns, the percentage, and a pace hint (Turn a little faster / Good pace / Slow down); it ends by itself once every sector is seen after a full turn (60 s at most). The web/HA Calibrate Compass button opens the same guide (HW-9b).
- 4.5.15: sky events, all worked out for the configured latitude/longitude: meteor showers with the radiant on the map and a shower card (UI-47); full-Moon names, Blue Moons and supermoons (UI-48); the Moon near a planet or bright star (UI-49); 20 named bright stars with tap cards (UI-50); lunar and solar eclipses seen from here, with alerts and a line on the Moon card (UI-51); Tiangong marker, passes, card, list row and alerts (UI-52); time scrub, a long press on the map (UI-53). New Sky Event Alerts switch (Celestial tab, web Celestial section) covers UI-47..51 and the solstice/equinox alerts. New sky_events.h (fitted precise Moon, eclipse geometry, tables). Location-specific wording removed from star and constellation facts.
- 4.5.14: solstice and equinox alerts, from 3 days before until the end of the day: "Winter solstice Dec 21 - shortest day of the year" (UI-41b).
- 4.5.13: Sun/Moon cards keep the searched times, not text: the card is written on every refresh, so units, clock format and live values are always current (UI-36c). Day length reads "Daylight 11h 58m, losing 6 min/day" (seconds near the solstices) in place of "Day 11h58m, 5m45s shorter".
- 4.5.12: Sun and Moon cards follow the Miles and 24-hour switches at once; their lines were cached for 10 min without regard to either (UI-36).
- 4.5.11: every text font (mono12/14/15/16/18/24) is anti-aliased (bpp: 4); ESPHome's default of 1 bit per pixel left the thin Roboto Mono strokes jagged on the panel. Host renders use Montserrat and did not show it (VER).
- 4.5.10: the Sun's distance from the Earth: on the Sun card ("Distance 1.003 AU (150.0 million km)", or mi) and in the list's HEIGHT column ("1.00 AU") (UI-36b).
- 4.5.9: constellation cards show the constellation's own stick figure (40 px, north up, east left) in place of the generic star (UI-46a; new generated sky_cfig.h, ~2.9 KB); GPS Satellites and GPS Altitude report state_class measurement again, so Home Assistant keeps their long-term statistics (NET-9).
- 4.5.8: the list's CL column reads STR for the Sun and LUN for the Moon (UI-40b).
- 4.5.7: the ISS pass line no longer sticks on "No ISS pass above 10° in 4 days": an empty pass list is searched again every 10 min once the ISS elements and the clock are in (DATA-6a). The first search could run before either was there and was never repeated.
- 4.5.6: switches Aurora Alerts and Planet Alerts (Celestial tab and web Celestial section, with icons; default on) (UI-41a); conjunction and parade alerts only within 3 days of the event (UI-41); planets keep their name tags when low, so Mars and Venus near the horizon are labelled (UI-40); icons on every web System entity (NET-9).
- 4.5.5: every details-card picture is 40 px, the Moon picture's size, in the card's top right corner: type icons (mdi_card40), the planet pictures (40 px set in sky_picons.h), the constellation star (UI-30).
- 4.5.4: alerts in one font (mono15, 1 pt over the old mono14) and 3 px lower (UI-41); details-card icons at the card's far right (UI-30); firmware version in the lower right of the Wi-Fi screen (NET-2b).
- 4.5.3: list directions carry a degree sign ("WNW 300°") (UI-10); tapping a constellation name opens a card with what the name means, its story, brightest star and a sight to find (UI-46).
- 4.5.2: the list shows each planet's own picture; web page has a Celestial section (Show Stars & Constellations, Stars Only After Dusk, Show Motion Trails, Show Planets) after Satellites; two compile warnings from 4.5.1 fixed (NET-6, UI-40b).
- 4.5.1: planets in the list (UI-40b); the Sun and Moon cards tell the Roman/Greek story of their names (UI-36a).
- 4.5.0: planets on the map with pictures and name tags, tap for a planet card (distance, light time, magnitude, the myth behind the name) (UI-40, UI-40a); status-line alerts in rotation: visible ISS pass, aurora, visible planets, upcoming conjunctions and planet parades (UI-41); Starlink trains (UI-42); markers below 10° dimmed and untagged (UI-43); Auto Brightness (UI-44); Night Mode, red after dusk (UI-45); launch dates on satellite and ISS cards (UI-24b); crash capture with a Last Crash sensor and debug-page lines (FAIL-10); settings in three tabs, Display, Location, Celestial, with icons for Planets, Sat Trails, Stars and After dusk (UI-16a, UI-33). One-off downloads after flashing: the Starlink list (its record gained a launch key) and the SATCAT list (for launch dates).

## Changes in rev 4.4
- 4.4.1: settings text light again: the tab panels and coordinate boxes set text_color (LVGL obj containers otherwise take the theme's dark grey) (UI-16a).
- 4.4.0: settings page in two tabs, General (cog: heading, coordinates, time format, brightness, miles) and Celestial (weather-night: LEO cone slider, layer switches) (UI-16a). New LEO Cone setting, 15-90° in 5° steps, on the Celestial tab and as the LEO Cone entity; applied on Save and restored at boot (UI-39).

## Changes in rev 4.3
- 4.3.12: Starlink cone 80° (above 10° elevation), marker pool 200 (DATA-3, UI-14). 90° was tried in 4.3.9–4.3.11: from 61.6°N about 380 Starlink are above the horizon, most of them in a dense band at the rim (the outer 10° of elevation covers more sky than everything inside it, and the 53° shells crowd the southern horizon). A 400-marker pool crashed at boot and the device rolled back; 200 runs cleanly. Pool creation now feeds the watchdog and logs its time; a short pool is logged.
- 4.3.8: the web page header logo (top left) is a Sky Tracker badge: sky disc, dotted orbit, satellite, Sun (NET-10a).
- 4.3.7: the tab icon now sticks: the web app replaced it with its house at start-up (NET-10).
- 4.3.6: the web page's browser-tab icon is a yellow sun (NET-10).
- 4.3.5: a layer switched on after boot (MEO, GEO, Starlink, LEO/debris) is drawn from the flash cache at once; a stale list refreshes on the next 5-minute element pass instead of holding the display for downloads (DATA-10). Many markers appearing together cause one sky redraw, not dozens (PERF-11). Firmware Version reads "ESPHome 2026.9.0 · Sky Tracker 4.3.5" (NET-9).
- 4.3.4: web page sections ordered Location & Sky, Satellites, Display, ISS, System (OTA form last); aurora notice in mono14 (NET-6, UI-38).
- 4.3.3: Debris is its own layer: it shows whenever its switch is on, even with LEO/MEO off (before, rocket bodies were filtered out with LEO) (UI-35).
- 4.3.2: black page background (#000000); sky disc a deep, slightly desaturated blue (#0B1220); colours blended against the sky follow SKY_BG (UI-11).
- 4.3.1: upgrade panel title and progress centred as a pair (UI-12).
- Everything listed under 4.2 after the USB flash (Sun/Moon cards, aurora, WMM declination, icons, flags, debris switch, larger text) ships as 4.3.0. From here fw_version is bumped on every install (patch for fixes, minor for feature batches) (BUILD).
- Details card: type icon centred vertically on the title line, with the country code and flag (UI-30).

## Changes in rev 4.2
- Flash layout: two 5.75 MB app slots plus a 4 MB `skydata` data partition (subtype 0x40). Needs one USB flash; settings (NVS) reset once (DATA-10).
- Orbital data is cached in flash and reused after a reboot, so a restart does not re-download from CelesTrak (DATA-10).
- Orbit-class switches LEO (Starlink is a sub-switch of LEO), MEO, GEO. Defaults: LEO on, MEO on, GEO off. GNSS and GEO lists are downloaded only while their switch is on (DATA-11, UI-28).
- MEO satellites drawn as square dots with a G/E/R/C constellation tag; GEO as small dim dots without labels; a class column (CL) on the list page (UI-28).
- Rocket bodies and debris (" R/B", " DEB") drawn as a trash-can icon in place of the dot and label (UI-28).
- HEO shown on the details card; HEO counts as MEO for the switches (UI-28).
- Coordinates kept to 3 decimals (about 110 m); HA observer step 0.001 (UI-16).
- Distances in miles or km: switch "Distances in Miles" (settings "Miles", default km) (UI-29).
- Settings: the Starlink switch is editable only while LEO is on (greyed otherwise) (UI-16a).
- Details card and list show an icon for the object type (UI-30).
- Map: the ISS is a space-station icon instead of the orange dot (UI-5); the Moon is drawn as its real phase, lit side toward the Sun, replacing the shadow-disc approximation (UI-6).
- Map: every satellite is an icon (type icon, orbit-class colour); GNSS satellites carry a small flag (USA/EU/Russia/China) in place of G/E/R/C; Starlink as dim uplink icons; GEO stays as small dots (UI-31).
- Layer counts in a column on the right edge, icon + number, one row per layer that is on (UI-32).
- A CelesTrak 403 hold (2 h) is saved to flash and survives a reboot (DATA-12).
- Settings: icons beside the LEO, Starlink, MEO and GEO switches (UI-33).
- Debris switch ("Show Orbital Debris" in HA, "Debris" in settings, default on) hides rocket bodies and debris (UI-35).
- With the details card up, any touch (sky, header, gear) only closes it (UI-24).
- Owner flag after the ISO country code on the details card; map GNSS flags now come from the same flag set (UI-34).
- Job requests merge while one of the same kind is waiting: no "job queue full" bursts during long downloads (ARCH-4).
- Sun and Moon near the horizon are pulled in so they sit wholly inside the horizon ring (no flat cut at N/E/S/W) (UI-6).
- Defaults now match Dan's settings (2026-09-25): 12 h clock, miles, MEO off, debris off, stars any time; observer 61.581, -149.439 (BUILD).
- Magnetic declination is computed for the location from WMM2025 (HA: read-only "Magnetic Declination" sensor); the fixed setting is gone (HW-9a).
- Tap the Sun or Moon (or the almanac Moon, lower right) for a card; the body's path across the sky is drawn with hour marks (UI-36).
- Aurora: NOAA planetary Kp (every 3 h) on the Sun card with an outlook, and an "Aurora Kp" sensor in HA (UI-37).
- Starlink cone widened to 70° (above 20° elevation); marker pool 96 (DATA-3, UI-14).
- Aurora notice on the status line (aurora icon, soft green) plus a faint glow on the map's northern horizon when aurora is forecast for tonight's dark hours; plain words instead of Kp (UI-38).
- Fixed: "debris off" was lost at boot (the data task started with the default); counts on the right are larger (UI-32, UI-35).
- Details card text 2 pt larger (mono14 body, mono18 title; card 352 px wide); status line 3 px lower so the aurora notice clears the title; debug page shows the age of the orbital data (UI-24, UI-27, UI-38).
- Build warnings fixed (dangling else in sgp4.h, NMEA copy in sky_sensors.h, and -Wall/-Wextra host findings).

## Changes in rev 4.1
- Optional GPS (ATGM336H, NMEA 9600 baud, RX only on GPIO42 (module pin 35)) supplies latitude/longitude and locks them (HW-8).
- User-facing text says "orbital data" instead of "orbit data"/"orbits"; the HA sensor is now "Orbital Data Age".
- The boot / Wi-Fi status page lists whether a GPS (and its fix) and a compass (and its chip) are connected (NET-2b).
- Fixed: layers switched off were still downloaded at boot (net_init copied a Config with both layers on) (UI-22).
- GPS diagnostics and baud auto-detect (HW-8a).
- Optional magnetometer (GY-271: QMC5883L/QMC5883P/HMC5883L, auto-detected on its own I2C bus, GPIO1 SDA / GPIO2 SCL) supplies the map heading and locks it; calibration, offset, declination and reverse controls (HW-9).

## Changes in rev 4
- Orbits computed on the board: CelesTrak orbital elements are downloaded twice a day and SGP4 runs on the ESP32. N2YO and its API key are gone (DATA, MOTION).
- Tap a satellite, Starlink or the ISS for a details card: az/el, height, range, speed, sunlit, orbit class/period/inclination, NORAD and international IDs. Tapping the ISS also draws its next pass across the sky (UI-24).
- The header countdown is replaced by a status line with clear, coloured messages (download failures, HTTP 403, stale data) (UI-25).
- Motion trails behind moving objects, switchable ("Show Motion Trails") (UI-26).
- The list page is a real table: Name, Country, Az, El, Height (UI-6).
- Diagnostic entities: uptime, Wi-Fi signal, IP, network, firmware version, free RAM/PSRAM, orbit data age, objects tracked, data status (NET-9).
- Backlight is now a 1-100 % number in HA and on the web page, not a 0-255 light (HW-6).
- Leftovers removed: N2YO code/entity/secret, boot diag lambda, per-fetch countdown.

## Changes in rev 3.5
- Star map: stars, constellation figures and names under the satellites, optionally only after dusk (UI-21).
- Satellites and Starlink can be switched off; a hidden layer makes no API calls and has no countdown (UI-22).
- Four new switches on the settings page and in HA; the settings keyboard appears only while a text field is being edited (UI-16).
- LVGL draw buffer moved to internal RAM (12.5%) to relieve the PSRAM bus (PERF-4).
- Diagnostic "Reboot" button in HA and the web UI; icons on every entity (NET-4).
- Clock font has "-" (no empty boxes before time sync); OTA panel title glyphs fixed and the panel text centred (UI-12).
- Seven major constellation figures drawn more prominently (UI-21).
- Fallback AP after 30 s with no reboot timers (NET-2a); a Wi-Fi status page that the device boots into, shown until Wi-Fi connects (NET-2b).
- Observer position shown top centre, between the title and the clock (UI-23).
- Boot diagnostic no longer walks the heap: heap_caps_get_largest_free_block() runs with interrupts off and glitched the panel (FAIL-9).

## Changes in rev 3.4
- Satellite name tags show the owner's country code, from the CelesTrak SATCAT (UI-18).
- Where satellites or their tags overlap, only the lowest satellite keeps its tag (UI-19).
- Sun rise/set bottom-left; Moon rise/set, phase name and a phase picture bottom-right (UI-20).
- The N2YO key is shown in plain text, not masked (NET-3).

## Changes in rev 3.3
- Brightness is one HA entity (the Backlight light). Web-page firmware upload is back on (HW-6, NET-1).
- The N2YO API key is editable from HA and the web UI (NET-3).
- Web server on port 80 (web OTA off). Open fallback AP named with the MAC suffix, plus captive portal (NET-1, NET-2).
- Starlink markers now move: the layer is fetched whole-sky so each Starlink has a velocity by the time it enters the cone (DATA-3, UI-4).
- Brightness is now a HA number (HW-6), and the settings text fields have readable text (UI-16).
- Fixed the solid black screen after uploads: the panel gets a software reset at boot (HW-7). buffer_size 50% stays but was not the cause (PERF-4, FAIL-1).
- There is a settings page behind a gear button (UI-16). It sets heading, latitude and longitude (decimal or DMS), time format, and brightness.
- The observer location can be changed at runtime (CTX-2, ARCH-10). Time format is new (UI-17). Backlight minimum is new (HW-6).
- Page flipping moved from the touchscreen to LVGL, so the gear gets its own taps (UI-2).

## Changes in rev 3.2
- Code and read-only data run from PSRAM, with 64-byte data cache lines (PERF-10). This fixes the remaining jitter and shift.
- The map can be rotated to any heading from Home Assistant (UI-15).

## Changes in rev 3.1
- Fixes the panel jumping on every update (FAIL-8): LVGL's dirty-area buffer is raised to 128 (PERF-8), and the map is drawn without transparency or shadows (PERF-9).

## Changes since rev 2
- PERF-6 now covers marker labels and colours only; HUD text may change on the tick (new PERF-6a).
- One geometry path. N2YO's ISS az/el is a logged cross-check, not a drawing input (DATA-5, MOTION-6).
- Arc parameters travel in the published snapshot. The loop never reads task history (ARCH-7, ARCH-5).
- UI-13 restyles only the layer that received fresh data. ISS data never restyles satellites.
- Marker pools are capped: 40 satellites, 48 Starlink (UI-14). Extra satellites are counted but not drawn.
- MOTION-5 decay is tied to the 2 s tick. Visible steps are now accepted (MOTION-7).
- UI-10 explains how lines are allocated and truncated. DATA-6 says when radiopasses is used.
- DATA-2 radius defaults to 90. The UI-8 countdown steps by 2 s by design.
- New: fetching and motion pause during OTA (BUILD-6). HA sensors read only loop-owned data (ARCH-9).
- ARCH-8 now requires heap_caps allocation for big containers, because malloc never reaches PSRAM on this build.
- MOTION-3 now documents the start-up catch-up that follows from it.

## 0. Context
CTX-1  Device: Guition ESP32-4848S040 (ESP32-S3, 16MB flash, 8MB octal PSRAM,
       480x480 ST7701S RGB panel, GT911 touch), ESPHome 2026.9 + ESP-IDF, LVGL 9.5.
CTX-2  Purpose: an always-on sky map showing satellites, the ISS, the Sun and the Moon
       for one observer. The default is Wasilla, AK: 61.581, -149.439, 100 m. The
       location can be changed on the settings page or from HA (UI-16).
CTX-3  Files: /homeassistant/esphome/sky-tracker.yaml (config) in the root; every C++
       source in /homeassistant/esphome/sky-tracker/ (sat_tracker.h: scheduling and LVGL
       drawing; sat_net.h: fetch task; sky_*.h, sgp4.h), listed in esphome: includes:.

## 1. Architecture (ARCH)
ARCH-1 HTTP and JSON work MUST run on a dedicated FreeRTOS task (sat_net.h),
       never on the main loop.
ARCH-2 The task MUST use esp_http_client directly with the certificate bundle,
       NOT ESPHome's http_request component, which assumes the loop thread.
ARCH-3 The `http_request:` block MUST stay in the config even though it issues no
       requests. It is what pulls in esp_http_client, esp-tls, the certificate
       bundle and ArduinoJson.
ARCH-4 Work reaches the task as jobs on a queue (ABOVE, STARLINK, ISS, PASS).
       Queueing MUST return immediately. A full queue is logged, and the job is
       retried on the next tick. One bit per job kind marks a job as waiting (a second request
       is served by that run); net_pause (BUILD-6) empties the queue and clears the bits with it.
       JOB_ELEMENTS is not queued before clock_valid(): its "loaded" stamps are clock_now().
ARCH-5 The task parses into staging copies. It swaps them into a pending slot
       under a mutex. The main loop collects them with drain() on its tick. drain()
       MUST NOT block: if the mutex is busy, it tries again on the next tick.
       drain() reports which layers (SAT, STARLINK, ISS, PASS) are fresh.
ARCH-6 LVGL MUST only ever be touched from the main loop. The task MUST NOT call
       LVGL, any ESPHome component, or sensor-publishing code. The one exception is
       ESP_LOGx logging, which ESPHome buffers safely from other tasks.
ARCH-7 Dead-reckoning history (each satellite's last sighting) belongs to the
       task alone, and only the task reads or writes it. Every published satellite
       record carries its own motion: unit position vector at the fix, fix time,
       rotation axis, angular rate, altitude rate, and a has-velocity flag.
ARCH-8 The task's stack is 12 KB in internal RAM (6 KB used at most; the astro task's is 5 KB, 2 KB used; both measured by the mem command, NET-16b). Response buffers, JSON documents,
       record lists, dead-reckoning history and marker pools live in PSRAM. ESPHome
       builds with CONFIG_SPIRAM_USE_CAPS_ALLOC, so plain malloc/new NEVER reaches
       PSRAM: these MUST use heap_caps allocation (PsramAlloc in sat_net.h).
ARCH-9 Home Assistant sensors read only loop-owned copies, never the pending slot.
ARCH-10 The observer location is written only by the loop, under the mutex. The task
       copies the configuration at the start of each job. Dead-reckoning history
       holds sub-satellite points, which do not depend on the observer, so a move
       keeps it. A move re-projects every marker at once (a snap) and refetches
       satellites, the ISS and passes immediately. Starlink keeps its 45 s offset.

## 2. Hardware constraints (HW)
HW-1   Panel pins, timings and 180° rotation come from the mipi_rgb model
       GUITION-4848S040. Rotation MUST be expressed as transform.mirror_x/mirror_y
       false, NEVER as `rotation:` (it is rejected when LVGL is attached).
HW-2   Touch is GT911 on the same I2C bus (SDA 19, SCL 45). A tap MUST flip pages,
       so touch orientation doesn't matter and MUST NOT be transformed.
HW-3   The backlight is LEDC on GPIO38, exposed to Home Assistant. It uses restore mode
       RESTORE_AND_ON, so it always boots on and keeps its brightness.
HW-6   The backlight output has min_power = `backlight_min` (default 0.10), with
       zero_means_zero. Every brightness from 1% up maps to at least that duty, so
       neither the slider nor HA can dim the panel to invisible. Only an explicit
       OFF turns it off. Raise the value if the lowest setting is still too dark.
       Brightness has ONE HA/web entity: the "Backlight" number, 1-100 % (slider).
       The light behind it is internal, because the web UI showed its brightness as
       0-255 (rev 4). There is no off from HA. The light's on_state keeps the
       number and the settings-page slider in step; both ignore unchanged values,
       so they can't loop.
HW-8   GPS (optional): UART RX on `gps_rx_pin` (GPIO42, module pin 35), 9600 baud.
       Not RXD0/GPIO44: the USB-serial chip drives that line and drowns a GPS out, pull-up so a missing module reads idle. "Present" = NMEA
       characters in the last 10 s. A fix = location < 5 s old, >= 4 satellites,
       HDOP < 5. After the first fix the location is locked: the observer follows
       the GPS (rounded to 4 decimals; saved only on moves of 0.0001° for the first
       fix and 0.001° after), settings-page fields are disabled, and HA/web edits are
       undone within 1 s. Before a fix, or once the module goes quiet, manual entry
       works. "Location Source" text sensor; GPS Satellites/Altitude diagnostics.
HW-8b (Removed) A one-off pin finder watched GPIO 43/44/42/41/40/1/2/39/47/48 with
       edge interrupts (VSYNC as control) and located the GPS on GPIO42.
HW-9   Compass (optional): on its own hardware I2C bus at 100 kHz, its pins chosen at run time (HW-9c; default GPIO1 SDA,
       GPIO2 SCL, the relay-3/2 pins, so again only without relays), probed at boot and every 30 s while
       absent: QMC5883L 0x0D (reg 0x0D = 0xFF), QMC5883P 0x2C (reg 0 = 0x80),
       HMC5883L 0x1E ("H43"). ESPHome's qmc5883l component covers only the first. Read at 5 Hz on the main loop,
       smoothed as a unit vector. Heading = atan2(Y, X) (negated with "Compass
       Reverse") + magnetic declination (computed from WMM2025 for the location,
       HW-9a; read-only "Magnetic Declination" sensor in HA) +
       "Compass Offset". Published to Map Heading with publish_state (no flash
       writes) when it moves >= 1°. While present, heading edits are rejected.
       "Calibrate Compass" records X/Y min/max for 30 s (hard-iron centre and
       soft-iron scale, saved in globals); the status line shows a countdown.
       Mounting: level, chip up, X arrow toward where the map top should face,
       away from the board, speaker and steel. 10 bus errors in a row = unplugged.
       Lambdas call esphome::millis(): the gps component pulls in TinyGPS++, whose
       own millis() makes the bare name ambiguous.
HW-8a  GPS diagnostics: a log line every 10 s (not sent to HA) and the debug page:
       RX pin level, edges/s (GPIO any-edge interrupt counted for 1 s in every 5,
       only until the first valid NMEA sentence), bytes/s, baud, NMEA checksums
       passed/failed. If the line is busy but no sentence passes for 5 s, the UART
       steps through 9600, 115200, 38400, 57600, 4800, 19200 baud.
HW-4   GPIO19/20/45 warnings are expected (panel and touch wiring) and MUST be ignored.
HW-7   The ST7701 MUST get a software reset (SWRESET 0x01, then 120 ms) before ESPHome
       initialises it. The board has no panel reset pin, and ESPHome's init
       sequence has no SWRESET, so after a warm reboot (every OTA install) the
       panel sometimes kept its old state and stayed solid black until a power
       cycle. tracker::panel_soft_reset() (tracker-common, shared with f1-tracker) bit-bangs the 9-bit 3-wire command on CS 39,
       SCK 48, MOSI 47 from an on_boot at priority 1100, before the SPI bus (1000).
HW-5   pclk_frequency MUST stay at the model default (12 MHz). Lowering it to
       10 MHz produced a blank screen.
HW-9c  Compass pins found at run time (no settings): ESPHome fixes an i2c bus's pins at build time, so the compass bus is
       made at run time with ESP-IDF's i2c_master driver (the driver ESPHome's touch bus uses; a free controller is picked;
       no ESPHome i2c: bus_b, no bit-banging). Every 30 s while no chip answers: each of the board's free header pins (1,
       2, 40, 41; the rest are the panel 0, 3-21, 39, touch and console 19, 20, 43-45, backlight 38, GPS 42, SPI 46-48, flash and
       PSRAM 26-37) is read as an input with the internal pull-down on; one that reads high has an external pull-up (an I2C
       module's 10k; a relay driver's input or a bare pin reads low). Nothing is driven before that, so a relay on pin 1, 2
       or 40 is never pulsed. Two or more such pins are tried as SDA/SCL in both orders (a QMC5883L at 0x0D, QMC5883P at
       0x2C or HMC5883L at 0x1E must answer); the pair that answers is kept ("compass bus: SDA GPIOx, SCL GPIOy" in the
       log). The driver's NACK errors are silenced while it looks. DRDY (the chip's data-ready output) is not used: the
       status register is polled at 5 Hz. Unplugging it (10 bus errors) starts the search again.
HW-9a  Magnetic declination is computed on the device from the World Magnetic Model
       WMM2025 (NOAA/NCEI + BGS, public domain; coefficients in sky_wmm.h, valid
       2025.0-2030.0), degree/order 12, for the observer's latitude, longitude and
       altitude and the current decimal year: at boot, whenever the location changes
       (GPS or settings), and daily. Checked against pygeomag to 1e-8° (Wasilla
       2026.73: 14.17° E, dip 74.29°). The same model's dipole terms give the
       geomagnetic latitude used by the aurora outlook (UI-37). HA gets it as the
       read-only diagnostic sensor "Magnetic Declination"; the old editable number
       and the mag_declination substitution are gone. Replace the coefficient table
       with WMM2030 when it is published (late 2029).

## 3. Data (DATA)
DATA-1 Orbital elements come from CelesTrak GP data (CSV/OMM, no key):
       GROUP=visual (the ~150 brightest satellites; the `sat_group` substitution),
       CATNR=25544 (ISS) and GROUP=starlink (~11k objects, streamed and parsed line
       by line, never held whole). Owner codes come from the CelesTrak SATCAT.
DATA-2 Elements are refreshed every 12 h, and only while Wi-Fi is up (NET-8). A
       failed download is retried after 10 min (2 h after an HTTP 403: CelesTrak refuses repeat downloads within 2 h and may block clients that keep retrying). The
       previous elements stay in use meanwhile.
DATA-3 "Orbital data age" is the time since the oldest group in use was downloaded
       (not the element epochs, which vary by object). Over 3 days is flagged on
       the status line and in "Data Status" (UI-25); positions keep being computed.
DATA-4 Hidden layers (UI-22) are neither downloaded nor propagated.
DATA-9 Element sets whose epoch is over 10 days old at download (decayed or lost
       objects) are dropped rather than propagated.
DATA-5 One data pull per day is enough for position and velocity: SGP4 gives both,
       and LEO errors grow to only a few km per day of element age.
DATA-7 Sun and Moon MUST be computed on-device (no network), using low-precision
       Astronomical Almanac formulae. Refraction is applied, and the Moon is
       corrected for topocentric parallax. Sunlit state is computed on-device from
       the Sun vector and a cylindrical Earth shadow.
DATA-10 Flash cache in the `skydata` partition: region A (ISS, visual, owners) at
       0x000000, B (Starlink) at 0x100000, C (GNSS) at 0x300000, D (GEO) at
       0x340000. Each region has a 4 KB header (magic, version, length, CRC32,
       download time) written last, so a torn write is never loaded. A group is
       saved right after a successful download and loaded at boot; its download
       time drives the 12 h refresh, so a reboot does not re-download.
       Regions are loaded at boot only for layers that are on. A layer switched on
       later is filled from its region at the start of the next element job (before
       any download, even inside a 403 hold); that job then ends, so the positions
       job draws it within about a second. A stale list refreshes on the following
       element pass (ELEM_PERIOD, 5 min). An empty region is re-read at most once a
       minute.
DATA-11 GNSS groups (gps-ops, galileo, glo-ops, beidou; de-duplicated, capped at
       200) are downloaded only while MEO is on; the geo group (capped at 740) only
       while GEO is on. GEO positions are recomputed every 5 min.
DATA-12 A 403 hold (next_try after an HTTP 403) is written to one sector of the
       skydata partition (0x0F0000, magic + CRC) and read back at boot, so a reboot
       inside the 2 h window does not retry.
DATA-12b The same sector keeps the time of the last re-entries download (SPECIAL=DECAYING). CelesTrak 403s a list asked for twice
       inside 2 h; the list was fetched at every boot (decay_next started at 0), so a few restarts in an afternoon, such as OTA flashes, got
       a 403 for all CelesTrak data. After a reboot the next try is its 6 h after that time.
DATA-8 A response larger than its buffer MUST be dropped with a warning. It MUST
       NEVER be parsed half-way.

DATA-6a ISS passes are computed on the device (next 4 days, peaks of 10° and up, 3 kept),
       again when the first has ended or the location changes, and every 10 min while
       the list is empty (once ISS elements and a valid clock exist).

## 4. Display (UI)
UI-1   Page 1 is a polar sky map: zenith at the centre, horizon on the outer ring,
       the map heading (UI-15) up and 90° clockwise from it on the right (north up,
       east right at heading 0), with rings at 30° and 60°.
UI-2   Page 2 is a text list. A tap anywhere except the gear switches between pages 1
       and 2. This is an LVGL on_click on each page, not on the touchscreen. The sky
       disc is not clickable, so taps fall through to the page.
UI-3   Satellite markers are coloured by orbit altitude (LEO < 2000 km near-white,
       MEO teal, GEO ≥ 35000 km amber) and labelled with their name. With the MDI
       icon font they are 14 px type icons (UI-31); without it, 7 px dots.
UI-4   Starlink markers are dim satellite-uplink icons (UI-31; 4 px dim blue dots
       without the icon font), drawn BEHIND satellites and NEVER labelled on the map.
       The cone is `starlink_radius` degrees from overhead (80: above 10° elevation). 90 (the whole sky) is not used: the horizon band holds more Starlink than the rest of the sky combined. Their names appear only in the list. Markers are bound
       to Starlinks that are in the cone now or will enter it within 90 s
       (extrapolated), and are shown only while inside it. The header count, the
       list and the HA sensor count only those in the cone.
UI-5   The ISS is a 20 px MDI space-station icon in orange (16 px orange dot with a white
       border if the icon font is missing), always on top.
UI-6   The Sun (20 px, with an opaque 30 px halo) and Moon (20 px phase picture, lit side toward the Sun) MUST sit above the sky disc and
       BELOW every satellite marker. The Moon is an ARGB canvas rendered like the
       UI-20 phase picture, its terminator turned so the lit side faces the Sun's
       projected position; redrawn when the lit fraction moves 0.4% or that
       direction turns 3°.
       This stacking order MUST be reasserted on each refresh, not left to creation order.
UI-6a  The Moon is drawn over the Sun, except while their icons overlap (centres closer than
       (30 + 20) / 2 px): then the Sun's halo is drawn over the Moon. A new Moon is 4-6 degrees from
       the Sun, a few pixels on the map at about 2 px a degree, and passes in front of it only in an
       eclipse; drawn on top, its dark disc looked like a transit (Oct 10 2026, 4 degrees south).
UI-6b  Rising and setting: the Sun, Moon and planets are drawn from an elevation of -0.5 degrees. The icon starts just
       clear of the horizon ring and slides in (an outward push of its own radius that dies out smoothly over twice its
       size in degrees: 15 degrees for the Sun, 8-9 for the Moon and planets), the true place from then on. While any
       part of an icon is outside the disc a black ring (a lv_draw_arc, 1.5 x the radius, over the icons, hidden the rest of
       the time) hides that part, so UI-7 holds: nothing is seen outside the disc. The list, cards and alerts still count a body as up from 0 degrees.
UI-7   Anything below the horizon MUST be hidden, not clamped to the rim.
UI-8   Header: title, satellite counts, clock. Under the title sits a two-line
       countdown, "Satellites {n}s" / "Starlink {n}s" ("Starlink off" when
       disabled). It updates on the 2 s tick, so it steps by 2 by design.
UI-9   Footer: the ISS direction, height and sunlit state, then the next pass with
       its time, countdown, peak height and direction.
UI-10  The list page MUST show a row for every object, in this order: header, ISS,
       Tiangong, Sun, Moon, planets, comets, the next launches; then satellites
       sorted by elevation, GEO, and the Starlink in the cone. The page scrolls
       vertically (drag, and it opens at the top). A tap on a row shows the page of the map
       with that object's details card open (ISS and Tiangong while above the horizon, Sun, Moon,
       planet, comet, satellite, Starlink, GEO, launch); a satellite the map has no marker for
       gets its card from its record. A tap on the header, a "+ N more" line or empty space
       flips the page as before. Only
       a sanity limit of 400 rows ends the list, with a "+ N more" line. The list
       sorts a copy.
UI-10c The list page has a title row like the other pages: "List" in orange at the left and a Close
       button (96x36 at 376,4, back to the map). The list scrolls in its own box (0,44, 480x436) under
       it, so scrolled rows are clipped at the box and never run under Close or the title. A tap in the box
       still flips the page (the box bubbles its clicks), a tap on Close goes to the map.
UI-10e The list's text is mono14 (2 pt over mono12), cells padded 4 px at the sides; the columns are
       26 (icon), 134, 42, 36, 78, 60 and 78 px (the widest cell of each fits: 15 characters of name,
       "NNW 345°", "12345 mi").
UI-72a Auto Close (switch on the Display tab under Night mode, with the timer icon; web Display group and
       Home Assistant "Auto Close"; on by default, kept across reboots): off, UI-72's idle close does nothing -
       Settings, the pages, the picture viewer, cards, an update or SD offer all stay until closed. The
       Poker Flat camera (UI-75) is never closed by it, on or off.
UI-10f A launch row's countdown ("T-1h 20m") sits in the EL column and spans the EL and HEIGHT columns
       (merged cells), the room it needs; the direction stays in DIR.
UI-10d The row lines are each row's TOP border, not the bottom: LVGL draws a BOTTOM border one pixel below
       its cell, outside the area it invalidates when the cell's text changes, so every changed cell erased
       its width of the line under the row above ("horizontal lines partially missing randomly", worst
       in the EL column that changes every second). The header's own top line is hidden (list_draw_cb).
       Host test: the line under the header survives a change of the cell below it.
UI-10b The list also shows the named stars (the 20 of UI-50, magnitude in the last column, class STR,
       gold) and the major constellations (rank 1-2, the ones the map names and has a story for,
       class CON) that are above the horizon, each group highest first, after the launches and
       before the satellites. They follow the map: only while it shows stars (the Stars switch,
       and "only after dusk"). A tap opens the same card as on the map (UI-46, UI-50). Icons:
       star, star-four-points (mdi_icon14).
UI-11  Palette (4.3.2): pages are black (#000000, PAGE_BG); the sky disc is a deep,
       slightly desaturated blue (#0B1220, SKY_BG); cards and panels #101B3D. Dim
       colours (Starlink icons, moon edge, arcs, trails) are mixed against SKY_BG.
       The sky colour is duplicated in the drawing code as SKY_BG and MUST be kept
       in step with sky_box bg_color in the YAML. The panel is IPS: black shows as
       dark grey with some edge glow, which the blue disc helps hide.
UI-12  Every firmware install MUST show the same card: the title "Updating firmware",
       a line for where it comes from ("Downloading" from GitHub, "Receiving the file"
       for the web page's, HA's or the IDE's upload, "Copying from the card" from the
       microSD card), "Keep the power on" in amber, and a progress bar. The bar alone
       shows how far it is: no percentage and no byte counts. When it is written the line
       reads "Installed, restarting". If the install fails the card MUST say "Update
       failed" and "Still running <version>", with a Close button. (Before 4.6.34 the
       upload had its own UPGRADING panel with a percentage and no bar.)
UI-13  A refresh restyles one layer in one pass, and only on a tick where drain()
       reported that layer fresh: SAT restyles satellites, STARLINK restyles
       Starlink, ISS restyles the ISS. No layer is ever restyled on a tick
       without fresh data. Spreading a layer's restyle across ticks has been tried
       and removed.
UI-15  The map heading (the compass direction at the top) is a Home Assistant number
       "Map Heading", 0-359°, restored across reboots, with the default set by the
       `map_heading` substitution. The compass letters rotate with it. A change
       redraws every marker once, snapping without the MOTION-5 offset. The list page
       always shows true azimuths.
UI-15a The map follows the compass calmly: a heading change redraws the whole map, and a compass in the hand moves a degree
       or two with every press on the screen, which made the page jitter and dropped touches. A change under 5 degrees is
       ignored; changes are applied at most once in 1.5 s and not while a finger is on the screen (nothing touched for 700 ms);
       a swing of 30 degrees or more is followed at once. The Find pointer and the calibration read the compass directly
       at 5 Hz and are not slowed.
UI-16  A light-grey gear (LV_SYMBOL_SETTINGS, 46 px target) in the lower right of
       page 1 opens the settings page. That page is skipped by tap-to-flip and has
       Cancel and Save, plus these fields:
       - heading, a whole number 0-359 (UI-16c, 4.6.44: while a compass owns the heading the field is
         locked and shows the live value, following the compass as the display turns; the "Heading from compass" and
         "Location from GPS" note shows on the Location tab only);
       - Location tab order (4.6.45): Coordinates (Dec/DMS), Latitude, Longitude, Heading, Offset, Compass; the lower rows are
         clear of the keyboard that opens over the bottom of the page;
       - Offset (HW-9c, 4.6.45), under the heading, with a plus-minus icon: the compass's mounting angle in whole degrees, -180 to 180 (the Compass
         Offset entity); enabled only with a compass connected (greyed out otherwise), validated and saved with Save;
       - Compass, under the offset: the Calibrate button (HW-9b); then the coordinates (the rows below them moved down);
       - latitude and longitude, as decimal degrees (4 decimals) or as DMS (degrees,
         minutes, seconds, and an N/S or E/W button); a Dec/DMS switch picks the
         format, and it is remembered. Decimal minutes with empty seconds are
         accepted (GPS style). Values are stored to 4 decimals;
       - time format, 12h or 24h;
       - brightness, a slider 1-100 that applies live. Cancel restores the
         brightness the page opened with.
       Text fields MUST set text_color explicitly: LVGL's theme default is dark grey,
       which can't be read on the navy background. A numeric keyboard edits
       whichever field was tapped last. Save validates
       every field, outlines bad ones in red with a message, and writes the values
       to the HA entities Map Heading, Observer Latitude, Observer Longitude and
       24-hour Clock, all restored across reboots.
UI-17  Clock and pass times are HH:MM in 24-hour mode, or h:MM AM/PM in 12-hour mode
       (default: 12-hour).
UI-17a Durations, everywhere (ages, countdowns, uptime, light time, day length, alerts),
       via sat::fmt_dur: under a minute "45s", under an hour "12m", under a day "1h 31m",
       else "2d 4h". Units always spaced; no zero padding; one format throughout.
UI-18  Satellite name tags end with the owner's country as an ISO 3166-1 alpha-3
       code ("NOAA 19 USA"), mapped from the CelesTrak SATCAT OWNER field. Owners
       with no country (ESA, ISS, ...) keep CelesTrak's code; an unknown owner shows
       no code. The fetch task loads GROUP=visual in one request at most once a day,
       then looks up at most 3 other catalogue numbers per satellites fetch; a new
       code appears on the next fetch. Answers are cached for the boot, unknowns are
       not asked again, and a failed lookup pauses lookups for 5 minutes.
UI-19  Name tags are placed lowest elevation first. A tag is hidden when its dot
       overlaps a lower satellite's dot, or when the tag would cover a tag already
       placed. The check runs every tick.
UI-20  Sun and Moon almanac, in the two bottom corners outside the disc (mono12).
       Bottom-left, y 412: "Sunrise|Sunset h:mm" (Sun yellow). Bottom-right,
       right-aligned 10 px from the edge: a 32 px phase picture at y 360, then
       "Moonrise|Moonset h:mm" (Moon white, y 396) and the phase name with percent
       lit (dim, y 412). The picture sits above the text because the gear (UI-16)
       and footer take the space below. Each line shows whichever event comes
       next; the event is the refracted centre crossing -0.27°, found in 20-minute
       steps over 24 h and refined by bisection. "up all day" is shown when a body
       stays up; a body that stays down gets an empty line (no "down all day").
       Phase names: New (<3% lit), Waxing/Waning Crescent, First/Last Quarter
       (47-53%), Waxing/Waning Gibbous, Full (>97%). Search results are refreshed
       every 15 min, when an event passes, and when the observer moves. Times follow
       UI-17.
       Phase picture: an ARGB8888 LVGL canvas, 4x4 supersampled (smooth limb), lit
       side C_MOON with slight limb darkening, dark side 0x2A3350 (earthshine). The
       lit side is on the right when waxing in the northern hemisphere and mirrored
       in the southern. It is redrawn only when the lit fraction changes by 0.4% or
       the side flips; its size comes from the canvas buffer, not the object, so the
       first draw works before layout.
UI-14  Marker pools are fixed at start-up: 72 satellite markers with labels (LEO and
       MEO) and 200 Starlink markers (80° cone; a 400 pool crashed at boot). Satellites beyond a pool are counted and listed but
       not drawn, and this is logged once per fetch.

UI-21  Star map (sky_stars.h, generated from d3-celestial 0.7.35 data, BSD-3,
       J2000): 288 stars to magnitude 3.5 plus 484 fainter stars that constellation
       figures pass through, 150 figure polylines and 89 names; about 8 KB of flash.
       - Drawn by the sky disc's own LV_EVENT_DRAW_MAIN callback, after its
         background and before its children, straight into LVGL's draw buffer and
         culled to the area being redrawn. No star image: a 270 KB PSRAM canvas was
         tried first and its read-back on every marker redraw starved the panel
         (garbage lines, vsync shift). Positions (about 13 KB, internal RAM) are
         recomputed every 120 s (~1 px of sky rotation) and at once when the
         heading, observer or switches change.
       - Seven major figures (Ursa Major, Ursa Minor, Cassiopeia, Orion, Cygnus,
         Leo, Taurus; sky::FIG_MAJOR) are drawn on top in a brighter blue at 2 px
         with round ends; all others stay faint 1 px lines.
       - Stars: 5/4/3/2 px for magnitude <0.5/<1.5/<2.5/<=3.5, 1 px for fainter
         figure stars, dimmer with magnitude. Figures: 1 px lines in a faint blue;
         a segment crossing the horizon is cut at the horizon.
       - Names of rank 1-2 constellations (46), in dim text, centred on the
         catalogue label point; dropped below 5° elevation, outside the disc, on the
         compass letters or on a higher-rank name. Every tick a name is hidden where
         it would cover a satellite dot or shown satellite tag (UI-19).
       - HA switches "Show Stars & Constellations" (default on) and "Stars Only After
         Dusk" (default off): with the latter on, the layer is shown only while the
         Sun is below -6° (end of civil twilight). Both are also on the settings page.
       - Positions are J2000 without precession: up to ~0.4° off (under 1 px).
UI-22  HA switches "Show LEO" and "Show Starlink" (default on), "Show MEO" and "Show
       GEO" (default off), and "Show Orbital Debris" (default off), also on the
       settings page. Off: the layer's markers are freed, its /above fetch is not
       propagated or downloaded, results already in flight are dropped, and its
       count lines disappear.
       On: fetched immediately. The ISS and passes are unaffected.
       Settings page: four switches in two rows (y 290 and 328); the status line
       moves to y 370. The number keyboard is hidden until a text field is tapped,
       and hides again on OK. Switch changes apply on Save, like the other fields.

UI-23  Header alignment: the clock (mono24) is at y 1 so its digit tops (8 px into
       the line) sit level with the tops of the "Sky Tracker" capitals (mono16 at
       y 4, 5 px into the line); the counts below it moved up to y 31.
       The observer's position is shown top centre (mono16, dim, TOP_MID y 4),
       between "Sky Tracker" and the clock: "61.5814°N  149.4394°W", or
       "61°34'53\"N  149°26'21\"W" when the settings page is in DMS mode. It updates
       when the observer or the format changes.

UI-24b Launch date on satellite cards ("Launched 3 Jan 2024"), from LAUNCH_DATE in
       the same SATCAT records as the owner codes (UI-18), kept per NORAD number and
       in the region-A cache (the OwnerRec padding). A cache without dates asks for
       the bulk list once. The ISS card shows 20 Nov 1998 (Zarya).
UI-24  Tap for details: tapping within 22 px of a satellite, Starlink or the ISS
       (ISS preferred) rings it and opens a card on the far half of the disc:
       name + country, az/el + compass, height, range, speed, sunlit, orbit class
       (LEO/MEO/GEO/HEO), period, inclination, NORAD and international IDs. The
       card follows live values and closes on any touch (the card, the sky, the
       header or the gear: that touch does nothing else), when the
       object sets, or after 90 s. Tapping the ISS also draws its next pass as an
       arc (24 points) with the peak marked.
UI-25  Header status line (replaces the countdown), coloured OK/warn/bad:
       "Waiting for the time...", "Downloading orbital data...", "Orbital data updated X ago",
       "Orbital data is X old; positions may drift", "Can't reach CelesTrak (...)",
       "CelesTrak refused the ... download (HTTP 403)" (retried after 2 h, CelesTrak's repeat-download limit; other failures after 10 min), each failure followed by
       "No orbital data yet" or "Using orbital data X old" and "retrying in Y".
       On screen, the all-is-well "... updated X ago" line clears 5 minutes after the
       download (warnings and errors stay); HA's Data Status keeps the full text.
       With only the ISS loaded it reads "ISS orbital data ...".
UI-26  Motion trails: each moving marker leaves 3 fading segments covering the
       last 30 s. HA/settings switch "Show Motion Trails" (default on).

UI-16a Settings tabs: under the header (the open tab's name, Cancel, Save) five icon-only tab buttons,
       91x44 at y 52 (x 4, 99, 194, 289, 384): Display (MDI monitor), Location (map-marker),
       Celestial (weather-night), Satellites (satellite-variant), Alerts (bell-ring); the
       active tab is 0x2D5BD0, the others 0x1A2547. Each tab is a panel (y 104, 336 high);
       only one is shown. Satellites: LEO cone (angle-acute icon), LEO | Starlink, MEO | GEO, Debris |
       Sat Trails, Stations. Celestial: Stars | After dusk, Planets | Comets, Milky Way.
       Alerts: Aurora | Planets, Sky events | Stations, Launch | Dockings, Lunar | Comets.
       The page always opens on Display; switching tabs hides the keyboard. Cancel
       and Save cover all tabs.
       Every obj container on the page (panels, coordinate boxes, tab rows) MUST set
       text_color: the theme gives obj containers dark-grey text, which children inherit.
       Display: Time format, Brightness, Auto bright (UI-44), Miles, Night mode (UI-45)
       (switches at x 232, hints in mono12).
       Location: Heading, Coordinates (Dec/DMS), Latitude, Longitude.
       Celestial: LEO cone slider (UI-39), then rows 44 px apart: LEO | Starlink,
       MEO | GEO, Debris | Sat Trails, Stars | After dusk, Planets. UI-33 icons beside
       LEO (satellite-variant), Starlink (satellite-uplink), MEO (crosshairs-gps), GEO
       (earth), Debris (trash-can), Sat Trails (star-shooting), Stars
       (star-four-points), After dusk (weather-sunset-down); Planets has Saturn's
       20 px picture (MDI 7.4 has no planet glyph; added from C++).
       Starlink (switch, label, icon) is disabled and dimmed while the LEO switch is off.
       Status text under the panels (y 446). Firmware version (fw_version
       substitution, also the ESPHome project version) in mono12, lower right.
UI-27  Debug page: hold the gear 1 s (LVGL long_press_time 1000 ms; a short tap still
       opens Settings via on_short_click). Refreshed once a second while showing,
       mono12: GPS pin/baud/bytes, state, fix quality, satellites used/in view, HDOP,
       position, altitude, age, UTC date/time, RMC status, speed, course, NMEA
       passed/failed, the last 6 raw sentences (62 chars); compass chip/address,
       calibration state, raw X/Y/Z, calibrated X/Y and |B|, centre/scale, magnetic
       heading; uptime, free internal RAM, Wi-Fi RSSI. Tap anywhere to return.
       (4.5.23: page headers in mono16, the same size as the SKY TRACKER title.)
       NMEA is read by sat::hw::nmea_feed (a 50 ms interval drains the UART) instead
       of ESPHome's gps component, so the raw text is available; GPS Satellites and
       GPS Altitude are template sensors.

UI-28  Orbit classes: LEO period < 128 min; HEO eccentricity > 0.25 (treated as
       MEO by the switches); GEO 0.9–1.1 rev/day with eccentricity < 0.1; MEO the
       rest. MEO markers are squares tagged G (GPS), E (Galileo), R (GLONASS) or
       C (BeiDou). GEO objects are 3×3 px dim dots drawn on the overlay (no LVGL
       objects, no labels); tapping one opens the card. Objects named " R/B" or
       " DEB" (or starting "DEB") show only an MDI trash-can glyph (U+F0A79, 14 px),
       centred on the position, never removed by label decluttering. The list has a
       CL column; GEO rows come after LEO/MEO, at most 4, then "+ n GEO".
UI-31  Map icons (when the MDI icon font is present): satellite markers are 14 px
       transparent boxes holding the UI-30 icon in the orbit colour; labels sit
       beside the 14 px box. GNSS labels are a 12x8 ARGB flag image (G USA, E EU,
       R Russia, C China) instead of the letter. Starlink markers are dim
       satellite-uplink icons. GEO stays as 3x3 overlay dots: from 61°N a few
       hundred GEO objects sit low along the south, and icons there would merge.
UI-32  Counts: rows SAT (satellite-variant), SL (satellite-uplink), GEO (earth), only
       for layers that are on, down the right edge under the clock, 26 px apart, 20 px
       icons and mono16 numbers;
       icon in a fixed column, number right-aligned. Text fallback without the
       icon font.
UI-33  Settings icons (mdi_card20), just left of each switch: LEO satellite-variant
       (white), Starlink satellite-uplink (blue; dimmed with its switch while LEO is
       off), MEO crosshairs-gps (teal), GEO earth (gold). Sat Trails, Miles, Stars
       and After dusk have none.
UI-34  Details card flag: 16x12 ARGB flag (flag-icons 7.5.0, MIT, rasterised into
       sky_flags.h, 78 countries keyed by ISO alpha-3) placed just after the ISO code at
       the end of the title; ESA gets the EU flag; none for other agencies (ISS, ...).
UI-35  Debris switch: a layer of its own. R/B and DEB objects from the visual list are
       shown exactly when it is on, whatever the LEO/MEO switches say (GEO debris also
       needs GEO, since it comes with that list). The visual list is downloaded and
       computed while LEO, MEO or Debris is on. Settings row 3 left, trash icon.
UI-36  Sun / Moon cards: tapping the Sun or Moon disc (or the almanac Moon picture)
       opens a card; any touch closes it (UI-24). Sun: az/el; rise and set; solar noon and
       peak elevation; day length and change from yesterday; civil dawn/dusk; golden
       hour (Sun 6° down to the horizon, this evening or tomorrow morning); dark window
       (Sun below -12°); aurora line (UI-37). Moon: az/el; phase name, % lit, age since
       new Moon; rise/set today; next full and new Moon dates; distance (km/mi) with
       "(supermoon)" when full and closer than 360,000 km; 40 px phase picture top right.
       Times from sampled crossings refined by bisection (~1 s); phases from the Moon-Sun
       elongation (~10 min vs USNO). Heavy parts cached 10 min. The current pass above the
       horizon (or the next one) is drawn as an arc with dots at whole local hours.
UI-37  Aurora: NOAA SWPC noaa-planetary-k-index-forecast.json (object or legacy array
       form), fetched every 3 h (retry 30 min), independent of CelesTrak holds. Outlook:
       visible arcs at 69.5 - 2 Kp degrees geomagnetic (a few degrees poleward of the
       oval's faint edge, 66.5 - 2 Kp; dipole from WMM2025); overhead if <= maglat - 2,
       low in north if <= maglat + 2, else unlikely (Wasilla: low N from Kp ~2.5,
       overhead from ~4.5); "sky too bright" if the Sun stays above -12°.
UI-40  Planets (sky_planets.h): Mercury, Venus, Mars, Jupiter, Saturn from JPL's
       approximate Keplerian elements (Standish, 1800-2050), Earth-Moon barycentre
       for the Earth, precessed to the equinox of date; magnitudes from the
       Explanatory Supplement phase laws, Saturn with its ring tilt. Checked against
       PyEphem: within 0.08° and 0.2 mag. Drawn above the horizon as 14 px pictures
       (sky_picons.h, generated) with a name tag in the planet's tint (kept below
       LOW_EL, unlike satellites: UI-43), above the Sun and Moon and below every satellite. Positions
       every 30 s and on view changes. Switch "Show Planets" (default on; Celestial
       tab) hides the layer and its alerts.
UI-40b List: planets above the horizon, highest first, after the Moon: the planet's
       14 px picture (drawn in the table's draw-task callback over a hidden placeholder
       glyph), name in the planet's tint, CL "PL" (Sun "STR", Moon "LUN"), direction, elevation, distance in AU.
UI-36c Sun/Moon card data: body_info_update keeps the searched times and distances (rise,
       set, noon, day length and its change, twilight, golden hour, dark window, Moon
       phase times) for 10 min, about 1000 Sun/Moon positions per Sun rebuild; body_text
       writes the card from them on every refresh. Day change: "gaining/losing N min/day",
       under 90 s in seconds, under 1 s "no change today".
UI-36b Sun distance: |Earth-Moon barycentre| from the UI-40 elements (planets::sun_dist_au),
       on the Sun card after Noon and in the list's last column.
UI-36a The Sun and Moon cards end with the myth behind the name (Sol/Helios,
       Luna/Selene), like the planet cards.
UI-40a Planet card (tap within ~15 px of a planet): Az/El, distance (AU and million
       km or mi), light time, magnitude ("visible now" when UI-41 says so), and the
       story of the name (Roman god, Greek counterpart, one fact); the 20 px picture
       at the right of the title. The card body wraps at the card width.
UI-41  Status-line alerts, when the status line would be all-is-well or empty
       (warnings and errors keep it), one at a time for 6 s each, in this order:
       ISS visible pass (from 30 min before a visible pass until it ends: "ISS
       visible 21:14 - NW to SE, 64° up", then "ISS passing now - look SE, 45° up");
       aurora (UI-38); each visible planet ("Jupiter visible - ENE, 12° up": at least
       10° up, magnitude 1.0 or brighter, Sun below -6°, or -3° for magnitude -3 and
       brighter); upcoming alignments within 60 days: a conjunction (two planets
       within 2°, both at least 5° up, magnitude 1.5 or brighter, Sun below -6°;
       "Mars & Jupiter 1.2° apart - Nov 16 morning") and a planet parade (4 or more
       such planets up at once; "Planet parade: Venus, Mars, Jupiter and Saturn - Nov 12 morning"; the details card names them too). The
       alignment look-ahead samples every half hour, one day per tick, hourly. Icons:
       MDI glyphs (space-station, aurora) or 20 px pictures (planets; the alignment
       icon), text in mono15 (every alert the same font) in the alert's colour, 3 px
       below the status line's position; icons 2 px above the text. Alignment
       alerts show only within 3 days of the event (ALIGN_ALERT_S); the scan
       still looks 60 days ahead.
UI-41d A tap on the header's left part (400 x 56 from the top left: icon, text and around them,
       clear of the counts and the sky disc) while an alert shows opens that alert's details: its object's
       card where there is one (the ISS or Tiangong overhead, a planet, comet, meteor shower,
       the Moon for full Moon and Moon-near alerts), else a details card (K_INFO) built from
       the live data, in the alert's colour and icon, no Find button: launch (mission, local
       date and time, countdown, site, status, distance and direction), space event (type,
       name, time, at the ISS), an ISS/Tiangong pass to come (rise, peak, set; its arc drawn),
       aurora and solar wind (Kp, NOAA nowcast, Bz), conjunction and parade, eclipse (times,
       totality, magnitude), season. With no alert the tap goes on to the page.
UI-38b No aurora alert for a faint aurora (Kp under 3.5) unless the OVATION nowcast says
       likely; the glow on the map is unchanged. Alerts rotate every 60 s (ALERT_ROTATE_S).
UI-41e Alert kinds with their own switch (Settings > Alerts and Home Assistant), all on by
       default: Space Station Alerts (ISS and Tiangong visible passes), Launch Alerts (UI-54),
       Docking Alerts (UI-54c dockings, undockings, EVAs). Launches and events no longer
       follow Sky Event Alerts.
UI-41f Lunar Alerts (on by default): the full Moon (UI-48), the Moon near a planet or bright
       star (UI-49) and lunar eclipses (UI-51). Sky Event Alerts keeps meteor shower peaks
       (UI-47) and their radiant on the map; solar eclipses, solstices and equinoxes follow Solar
       (UI-41k).
UI-41j The Alerts tab in two columns of seven: the sky on the left (Aurora, Planets, Sky events,
       Lunar, Solar, Space wx, This day), spaceflight and comets on the right (Launch, Dockings,
       Splashdowns, Stations, Comets, Re-entry, Countdown); the web Alerts section follows the same order (NET-6a); rows
       44 px apart from y 20; the planets' alignment picture at (130, 62).
UI-68c The "Update available" prompt shows the release's notes: the manifest's ota.summary (the
       GitHub release text, which the release workflow copies in), read from ESPHome's update
       entity (update_info.summary). The card grows to 440x440 with the notes in a 400x244 box that
       scrolls (mono16), the buttons below it; Markdown's * ` and # marks are dropped, runs of blank
       lines squeezed, the text folded to the fonts (UI-78), at most ~1.5 KB. Without notes the
       card is as before. The other prompts (checking, up to date, installing) keep the short card.
UI-73  Space weather (NOAA SWPC products/alerts.json, ~40 KB, every 30 min; net::do_swx): the
       newest current notice of each kind: geomagnetic storm watches (WATA: the forecast day with
       the highest G level, shown until that UTC day ends), storm alerts (ALTK, Kp 5 up, 4 h) and
       warnings (WARK, Kp 5 up, until "Valid To" / "Now Valid Until"), flare summaries (SUMX: the
       class, its maximum, the R level; 12 h) and proton events (ALTPX: S level; 24 h). One on the
       status line (storm now, warning, watch, flare, proton), mdi:sun-wireless in 0xFFD27F:
       "G2 storm watch tomorrow - aurora possible", "G2 geomagnetic storm now - Kp 6", "Kp 5 storm
       expected until 21:00", "M6.7 solar flare at 07:48 - R2 radio blackout", "S1 solar radiation
       storm". Its card lists them all, each with what it means. Switch Space Weather Alerts (on).
UI-74  Re-entries (CelesTrak SPECIAL=DECAYING CSV, ~17 KB, every 6 h, after the CelesTrak hold
       check; a failure other than a 403 says nothing): the time from the decay rate, epoch +
       (16.55 - n) / (2 x MEAN_MOTION_DOT) days, +/-30 % (at least 1 h); those within 2 days (from
       6 h past), soonest first, at most 12; for each, the highest pass above the horizon before it
       comes down (SGP4, 60 s steps). The status line shows a rocket stage or satellite (not
       debris) due within 24 h, one passing 10 deg or more over the observer first, mdi:fire-alert
       in 0xFF8A65: "FLOCK 4Q-31 re-enters in ~5h 19m - over you 23:48, 12 deg W". Its card lists
       up to five (debris too), each with its launch year (from the international designator), and
       says how rough the estimates are. Switch Re-entry Alerts (on).
       (The Aerospace Corporation refuses automated requests; ESA's predictions need an account.)
       The card is at most the sky view's height less 32 px; a longer list scrolls vertically (4.6.56).
UI-75  All-sky camera: the University of Alaska Fairbanks Geophysical Institute's Poker Flat camera
       (allsky.gi.alaska.edu): its live feed (src/checkLive.php?cam=poker-flat, an event stream: the
       first event, view "1") names the picture; by day a card saying when it runs. The fisheye
       fills the top square of the 514x600 JPEG: decoded as it arrives (UI-59f) with a 176/180 px
       round edge; frames over 2:1 are halved by TJpgDec first. The picture viewer's fourth tab
       ("UAF", when no planet tab) and a "Sky cam" button on the aurora, solar wind and space
       weather cards; refreshed every 10 s while open (the feed's own rate), and it is not closed by the 60 s idle close (UI-72). Caption "UAF Poker Flat all-sky camera,
       Alaska"; by day "Off until dark".
UI-76  Launch countdown (sky_rocket.h): from T-10 min to liftoff a full-screen card on the top
       layer: "Launch countdown", the mission (mono18), rocket and pad (mono16), T-MM:SS in mono72
       (0xFFC46B), Launch Library's status (GO for launch / HOLD / Time to be confirmed), the local
       liftoff time and a red "WEBCAST LIVE" pill (LL2 webcast_live). Updated 5 times a second;
       closes at T-0 (the launch animation, UI-69, then plays), on a slip past the window or a
       scrub; a tap puts it away for that launch. Not for "TBD" times. In the last 90 min the
       launch list is fetched every 15 min, from 30 min before to 10 min after T-0 every 5 (Launch
       Library only; 12 of its 15 calls an hour), so a T-0 moved inside the window is followed (a
       Starlink T-0 moved 22 min at 10-min polling was missed, 4.6.42). The T-0 scene (UI-69) does
       not play while the status is Hold or TBD. Switch Launch Countdown (on). Comp:
       docs/comps/launch_countdown.png.
UI-76c The clock is seven fixed cells ("T-MM:SS", one mono72 digit wide each, each clipping its own
       contents). A digit that changes gets a new label on top of the old one; over 250 ms (linear) the
       new fades in as the old fades out, and the old label is then deleted. Only the changed cell redraws.
       (4.6.58 shipped a drop-in with a bounce, which started a digit height above its cell and looked as if it came out
       of nothing; replaced by the crossfade in 4.6.59.)
UI-77  On this day (sky_history.h, 108 built-in events, in sky_extra.cpp): the event for the local
       date, shown in the alert rotation for 10 minutes in every 30 ("This day in 1957: Sputnik 1,
       the first artificial satellite, is launched"), mdi:calendar-star in 0xC5B3F0; its card
       lists the day's events with how many years ago. Switch On This Day (on).
UI-77b A picture on the On this day card: when the card opens, the event the alert showed has its picture fetched (job JOB_HISTIMG)
       from Wikimedia Commons (https://upload.wikimedia.org/wikipedia/commons/thumb/..., a 330 px baseline JPEG of at most
       150 KB, public domain or CC0, one chosen for each of the 108 events by tools/gen_hist_pics.py, listed in
       sky_hist_pics.h; 106 of the 108 have one, an event with none shows the text alone). It is decoded alongside the download
       (UI-59f's way) and box-filtered to at most 240 x 160 into a PSRAM buffer (77 KB at most; the JPEG and the filter's sums,
       ~380 KB, are taken for the job and freed), shown under the text row by row as it arrives ("Loading the picture..." until
       the first rows), and freed when the card closes. Every downloaded picture (Sun, Moon, Earth, region, Alaska, this one)
       is shown progressively; the planets' are built in. A 429 reply is retried after 4 and 8 s. The user agent names the
       project's address (Wikimedia's policy). Nothing is stored in flash but the 108 paths (~9 KB). tools/hist_queries.txt,
       hist_overrides.txt, gen_hist_pics.py and hist_emit.py find and list them (public domain or CC0 only, baseline JPEG).
UI-78  Glyphs: the text fonts (*glyphs) hold printable ASCII except ^ ` { } \, plus ° · ±; the icon
       fonts hold the MDI icons listed with them. Every string the firmware writes uses only these
       (checked across the sources and the YAML's labels). Text from the feeds is folded as it is
       stored (net::fold_text): accented Latin letters to their base letter (U+00C0..U+017F, by
       Unicode decomposition), dashes and minus to "-", curly quotes to straight, no-break and thin
       spaces to a space, the ellipsis to "...", anything else to "?".
UI-79  Re-entry animation: when the clock passes a listed re-entry's estimate (UI-74; for up to 15 min
       after it, once per object, only while the map is showing (not under the picture viewer), Re-entry Alerts on, not while scrubbing time), a fireball crosses the sky
       view for 2.6-4.4 s: a white-hot head, a tail cooling to orange and red, the body breaking
       into 2-5 fainter pieces (1-2 for debris) at 30-62 % of the run, then burning out. Every
       one is random: the start (55-90 % of the radius out), the heading (within 60 deg of
       "towards the middle"), length, bow and wobble of the path, the pieces' headings and
       reach. Drawn in the overlay layer (sat_tracker.h reentry_fx); a 40 ms timer exists only
       while it plays and redraws just the box it covers. It marks the moment: the estimate is
       only good to hours and the path is not a prediction.
UI-80  Webcast QR code: while the countdown (UI-76) has a live webcast, a QR code centred between the "Liftoff"
       line and "Tap to close" (no caption; 4.6.45) opens the webcast on a phone. The webcast badge is a small red
       "LIVE" pill in the top right corner (it was "WEBCAST LIVE" in the lower middle, where the code now is), and the
       GO/HOLD and Liftoff lines sit higher (4.6.55: at y 252 and 278, a clear gap above the code) to make room. The link is the best-ranked https
       one of the launch's vid_urls (Launch Library 2, lowest priority number; up to 99 chars;
       none: no code). LVGL's QR code (lv_qrcode, CONFIG_LV_USE_QRCODE; error correction M,
       the version picked to fit the link), black on white with its quiet zone, 118 px square.
       Checked against a QR decoder.
UI-80b Event webcast: a space event's details card (UI-54c: a press conference, a docking, an
       EVA...) ends with a 120 px QR code (the same lv_qrcode, black on white) to the best-ranked
       https link of the event's vid_urls, centred under the text as the last row of the card's
       column (no caption); none: no code. Only an event's card shows one.
UI-83  A dinosaur on the About page: touching the Sky Tracker logo there makes a green dinosaur walk
       across the screen, stop, and roar a word in a speech bubble (2-3 s), then walk on and leave; a touch
       ends it. The art, walk and drawing code are copied from f1-tracker (its own random walk is f1's);
       NOT in tracker-common, by decision. Drawn over a snapshot of the page (RGB565A8 sprites, ~290 KB of
       flash, a 460 KB PSRAM snapshot while it walks; no snapshot memory: no walk). sky_dino.h, compiled in
       sky_extra.cpp (BUILD-7). The logo and the Play Dinosaur Animation button (web, HA) start it; it begins already
       walking in, and a touch in its first 2.5 s is ignored (a second tap on the logo was ending it unseen).
       The Play Launch / Undocking / Splashdown / Dinosaur Animation buttons are the web page's Animations group.
UI-85  The octopus: a mimic octopus (brown with cream bands) visits the map 2-3 times an hour, ~10 s: it jets in from
       beyond an edge or a corner of the screen (chosen at random each visit, eight ways), fast and slowing as it arrives (like the dinosaur's entrance; the heavy first refresh does not
       count against the entrance), says a line (a speech bubble above it), morphs into ONE thing chosen at random for the visit, with a
       line to match: a lionfish (arms fanned out, redder), a banded sea snake (two arms stretched out in a wave, the
       rest drawn in, dark with white bands) or the ISS (arms straight out to each side, blue and gold, like the solar
       arrays), then turns back, squirts a cloud of ink and jets off by another edge or corner (random, never the one it came in by). Each beat's line is drawn at random from a pool (arrival 24, lionfish 7, sea snake 6, ISS 7, ink 9: the arrival, the morph and the ink; never the line said last time from the same pool). The first
       visit is 8-15 min after the clock is valid, then 15-35 min apart. Drawn over a snapshot of the map (UI-69o),
       painted off-screen: each model step (~11 fps) copies the box's screen from the snapshot into a 480 x 480 RGB565
       composite, paints the octopus on it through an LVGL canvas layer, and invalidates the box, which the backdrop blits
       as one opaque image (painting the arms strip by strip straight into the one scanned-out framebuffer took ~200 ms a
       frame and tore badly); the octopus is painted by a small rasteriser of its own (discs and spans into the RGB565
       buffer with an anti-aliased edge: arms as overlapping discs every ~3 px, an outline pass then a banded fill, suckers,
       the mantle an ellipse with bands, the eyes with a slit pupil and a lid, the ink translucent discs; LVGL's line and arc
       drawing took 192 ms a frame on the unit), the bubble a rounded rectangle, a triangle and one label through a canvas layer; the model steps at ~16 fps and only its box is redrawn. A visit
       starts only when the sky page is showing, the top layer is empty, nothing has been touched for 20 s, no
       launch or ISS docking/undocking is within 15 min, and no other animation plays; a launch, docking or
       splashdown animation, or a touch, ends it. No snapshot memory: no visit. The Octopus Visits switch (web,
       HA, restored, on by default) turns the visits off; the Play Octopus Animation button (web Animations group, HA)
       plays one now. sky_octopus.h, compiled in sky_extra.cpp (BUILD-7); it reports its frame rate as Last Animation FPS.
UI-85c The dinosaur's hunting walk: three in four of its random walks (UI-85b) go to a Sun, Moon or planet that is up
       on the map (chosen at random; with none up it walks as usual). It enters from the side nearer the target,
       stops with its snout at the object, says one of 30 hungry lines (some name the object: "The Moon", "Mars"),
       chews for 1.8 s (the object disappears in the middle of it: the walk's backdrop is taken again without it)
       and says one of 30 tasty lines, then walks on; the object is back when the walk ends. A line is not repeated
       within the last 12 walks of its kind. sky_dino.h and sky_dinologic.h (the lines, the timing); sky_octopus.h
       dino_hunt picks the target. The debug command `dinoeat` starts one now. Not in the changelog (easter egg).
UI-85d The octopus's meals: a third of its visits (random, one draw with the Taurus case) it eats a constellation
       instead of morphing: if Cancer or a fish (Pisces, Piscis Austrinus, Volans, Dorado) is on the map now (its name
       fits above the horizon inside the disc, Stars layer on, at least two lines of its figure) it jets in to hang
       over it (a figure too high on the screen for that, with the mantle off the top: beside it, towards the
       middle of the map, reaching across to pluck it) and says it likes it (a line from a pool: "Ooh, a crab! I love crab." / "Fish! My favorite."). The figure
       and the name are taken off the map before the visit's backdrop is (the stars stay); the octopus paints the
       figure's lines itself: from 3.9 s up to five arms reach down and take hold of points of it (the arm tips on
       the points), the figure is lifted, grown and turns gold, and from 4.9 s the arms pull it in to the beak,
       shrinking to nothing at 6.1 s (the gulp: the mantle squeezes); it says it was good ("Crab. Perfectly
       crunchy." / "Fish. Very fresh."). The figure is back on the map when the visit ends. About 1 visit in 100
       the meal is Taurus (when up): "A bull? Okay, why not." ... "All bull. No shit." With none of them up it is an
       ordinary visit. The debug command `octoeat [0 crab|1 fish|2 bull]` plays a meal now (nothing, not an ordinary visit, when none of it is up). Render (Taurus):
       docs/renders/octopus_meal_strip.png (host test with OCTO_EAT_GIF=1).
UI-84  Fact cards: touching the picture of a planet (Planets tab), the Sun or the Moon (their tabs) opens its card over
       the picture (440 x 352 at 20,52: the tabs and the strip stay): the name, Discovered (who and when), Named for
       (the legend) and Facts, with a dim "Tap to close" at the bottom (as f1-tracker's detail card). Mercury, Venus,
       Earth, Mars, Jupiter, Saturn, Uranus, Neptune, Pluto, Sun, Moon (sky_facts.h); each text fits the card (a host
       test checks it). Touching the card puts it away; another tab or planet closes it.
       The Planets tab: the picture (300 px) and its two caption lines are centred between the tab buttons and the
       strip; Mars, Jupiter and Saturn are made as large as the others (tools/refine_photos.py); the strip's Mercury,
       Venus, Mars and Jupiter are photos (sky_photos_icons.h, tools/gen_planet_icons.py) like Earth, Uranus, Neptune
       and Pluto, and Saturn keeps its drawn icon (a cut-down photo looked bad); the Blue Marble shows its whole disc;
       Tonight's phase (Mercury, Venus, Mars) is at the lower right above the strip with a 22 px extra hit zone, its
       label a target too. The ALASKA tab (the old UAF tab) has the same layout with a strip of two 130 px chips, 16 px
       apart (the gap shrinks as chips are added): Poker Flat's all-sky camera (aurora icon) and NOAA's picture of the
       region (satellite icon; where a region covers the place), both 300 px.
UI-86  Swipe between planets (the touch is read every 16 ms, was ESPHome's 50 ms default, so LVGL's 16 ms reads see new points): on the Planets tab a swipe left shows the next planet and a swipe right the one before, in the
       strip's order (Mercury, Venus, Earth, Mars, Jupiter, Saturn, Uranus, Neptune, Pluto; the ends wrap). It does not
       act while a fact card is open or on the other tabs, and the touch that ends a swipe is not a tap (it neither opens
       the facts nor picks a chip). Press and release on the viewer's root (the picture and chips pass them up): the release of a drag of 10 px or more is
       never a tap; a horizontal one (28 px, at least twice its height, within 700 ms) steps (as f1-tracker, its decision
       202). LVGL's own gesture event was tried first: it came after the click, so a swipe on the picture opened the facts.
UI-86b On the Alaska tab (Poker Flat, NOAA <region>) a swipe, as UI-86 defines it, in either direction shows the other picture; with no NOAA
       region for the unit's position there is nothing to swipe to. The chips bubble press and release to the screen's handler.
UI-40c The planet card's 40 px picture (and Saturn's chip in the Planets strip) is made from the built-in photo (tools/gen_planet_icons.py,
       sky_photos_icons.h): round for Mercury .. Jupiter, Saturn cropped to its rings with the black made transparent. The drawn
       icons (sky_picons.h CARD) are no longer used there.
UI-86a While any other planet shows on the Planets tab, the Earth picture (GOES, planet_view_update -> img_request) is requested
       in the background on its usual 10 min refresh, so the swipe to Earth shows it at once instead of the Blue Marble.
UI-29b Fixed texts write their lengths as {km:22}, {km:1.39 million}, {kmh:2,000} and {km2:2,000}; units_text() gives them in km, km/h and
       km2, or in mi, mph and sq mi to three digits once past 1,000, as the Distances in Miles setting says. Used by the fact cards, the planet
       stories and the history alerts; the Earth picture's "Seen from 35,786 km" is formatted with dist(). Solar wind speed stays in km/s (a
       physical unit, as NOAA gives it), GPS altitude in metres, and the GPS speed on the debug page in km/h.
UI-41k Solar Alerts (on by default; mdi:weather-sunny, HA "Solar Alerts", web Celestial after
       Lunar): solar eclipses seen from here (UI-51) and solstices and equinoxes (UI-41b).
UI-41m Swiping the alert (the tap zone of UI-41d) left shows the next alert, right the one before
       (28 px, at least twice as far across as up or down, within 700 ms; wraps). The rotation goes on
       from there, each alert for a minute. The touch that ends a swipe is not a tap.
UI-41o Data status card: the status line's warnings and errors (status_text: a download that failed, orbital data
       stale) show an icon at the left like an alert (mdi alert, amber, for a warning; alert-circle, red, for an error)
       and a tap on the line opens a card, "Data warning" or "Data error": the full status text, the age of the last good
       download and, for HTTP 403, 502/503/504, an unreachable server or a cut-short download, a sentence on what it means.
       The line keeps its own font and place (the text is longer than an alert's). Only when no alert is showing.
UI-41n The picture viewer logs the free PSRAM and internal RAM when it opens. While another picture is
       downloading it says so ("Waiting for another picture to finish downloading") instead of
       showing a bare page, and a picture that failed for lack of memory is asked for again after
       10 s (not 90 s) with "Not enough memory just now".
UI-41g Comet Alerts (on by default): a comet bright enough to see (UI-63). The Comets map layer
       (Celestial) must be on too: a comet not on the map raises no alert.
UI-72  After 60 s untouched (lv_display_get_inactive_time), checked every 2 s: Settings closes as
       Cancel (nothing saved, brightness restored); the list, debug and About pages go back to
       the map; the picture viewer, Find, the time scrubber and a details card close; an "Update
       available" or microSD offer closes as Not now. Never the boot / Wi-Fi page, an animation,
       an install or a microSD flash in progress.
UI-67a About page logo (and, from 4.6.44, the boot page's logo too: the same shooting star, scaled to its 200 px): a shooting star now and then (first ~1.2 s after the page opens, then
       every 3-7 s; 0.6-0.85 s each) in the open sky above the logo's satellite: starts near the
       top left, falls down-left at 222-240°, a slight random sideways bow, quick then slowing.
       White 3 px head, a tail fading back along the path. Burn-out over the last 30 %: the head
       flares (to ~5 px, warming to orange, with a soft glow) then shrinks away while the tail
       shortens and fades. Drawn by an overlay on the logo (LV_EVENT_DRAW_MAIN), a 30 ms timer
       invalidating only the logo while the page shows. Comps: docs/comps/about_meteor.gif,
       about_meteor_strip.png.
UI-71  Every progress bar (picture downloads, internet and microSD updates) uses C_BAR 0x2D5BD0 on
       C_BAR_BG 0x1A2547.
UI-41h Splashdown Alerts (on by default): Launch Library "Spacecraft Landing" events whose name
       says splashdown; other events stay with Docking Alerts. Their alert has the parachute icon.
UI-54d The details card of a launch, splashdown or docking alert shows the country's 16x12 flag
       after its title, as satellite cards do (UI-34); the status line shows none: a launch's pad country (Kourou: ESA, Baikonur: Russia; RocketLaunch.Live by the
       country's name), an event's from the spacecraft in its name (Dragon, Cygnus: USA; Soyuz,
       Progress: Russia; Shenzhou, Tianzhou: China; HTV: Japan).
UI-41c Alert icon placement: after the text is set, the icon (glyph or picture) is placed so
       its ink is centred on the text, from the first line's cap top to the last line's
       baseline, from the fonts' glyph metrics (lv_font_get_glyph_dsc).
UI-41b Solstices and equinoxes (next_season: the Sun's apparent ecliptic longitude at a
       multiple of 90°, low-precision Sun and Newton steps; within 15 min of USNO) in the
       alert rotation from 3 days before until the end of that local day, Sun glyph in
       C_SUN: "Winter solstice Dec 21 - shortest day of the year", "Autumn equinox
       tomorrow - day and night nearly equal"; names swap south of the equator. No switch.
UI-47  Meteor showers (ev::SHOWERS: Quadrantids, Lyrids, Eta Aquariids, Perseids, Draconids,
       Orionids, Leonids, Geminids, Ursids; IMO peak solar longitude precessed to date,
       ZHR, radiant, active span, parent). Alert from 3 days before the peak to the end
       of the peak's local day: "Geminids peak Dec 14 evening - up to 150/hr, dark sky"
       (Moon: under 35% "dark sky", under 70% "some moonlight", else "bright Moon").
       From 3 days before to 1 day after the peak the radiant is drawn on the map (a
       small burst and the name, C_METEOR) when above the horizon; a tap opens its card
       (radiant Az/El, peak, rate, active dates, Moon at the peak, parent).
UI-48  Full Moon, on its day and the day before: "Hunter's Moon tonight - full at 13:40"
       / "Beaver Moon tomorrow"; northern monthly names, Harvest Moon (nearest the
       September equinox), Hunter's Moon (the next), Blue Moon (second in a calendar
       month), supermoon (under 360,000 km). South of the equator: "Full Moon".
UI-49  Moon near a planet (magnitude 1.5 or brighter) or Aldebaran, Regulus, Spica,
       Antares, Pollux: searched every 10 min over the next 18 h, hourly, dark sky (Sun
       below -6°) with both at least 5° up; within 5°: "Moon near Jupiter tonight - 2°
       apart", or "Moon 2° from Jupiter now".
UI-49b Its alert's details card: "Moon & Regulus", when they are closest and how far
       apart, and for a star its constellation, magnitude, distance and fact.
UI-50  Named bright stars (ev::BRIGHT, 20): a tap within ~15 px of one (stars shown)
       opens a card: Az/El, magnitude, distance in light years, constellation, one fact.
UI-51  Eclipses seen from here, the next three within 3 years, found one syzygy every 2 s
       (restarted daily and on a location change). Precise Moon: a series fitted to
       PyEphem (ELP) positions, rms 0.002°. Lunar: Meeus shadow radii (1.02
       enlargement), type and magnitude, contacts by bisection, kept when the Moon is up
       during the umbral phase (penumbral: magnitude 0.7 and over). Solar: topocentric
       Sun-Moon separation against the radii, only the part with the Sun up; partial,
       annular or total here. Checked against NASA dates and PyEphem magnitudes (within
       0.005). Alert from 3 days before: "Total lunar eclipse tomorrow 07:16-08:28" (the
       total phase when there is one), "Partial solar eclipse Jun 12 10:12, 23%"; "...
       now - until 08:28" during. The Moon card ends "Next eclipse Dec 31 '28: total lunar".
UI-87  Eclipse view (sky_eclipse.h, sky_extra.cpp; sky_events.h solar_view/lunar_view/shadow_axis_point/moon_subpoint; sky_coast.h from
       tools/gen_coast.py, Natural Earth 110m coastline, public domain): a 480x232 picture drawn per pixel (solar: the Sun with
       limb darkening, the Moon's disc at its real topocentric offset and size, the corona only at totality, the ring of fire when
       the Moon is the smaller disc; lunar: the built-in full-Moon picture (sky_moon_full.h, tools/gen_moon_photo.py; turned over for a southern observer) with Meeus' umbra and penumbra at their real radii and offset, north up
       and east left, flipped for the southern view), a 240x120 equirectangular map (day side or the side that sees the Moon shaded,
       the solar shadow path every 8 min over 5 h, the eclipse now, you), a timeline and words. Live it follows the real clock every
       2 s; a replay runs first to last contact in 30 s at ~3 fps (a step is ~150 ms on the unit). Opened by the two web buttons (UI-87 is not on the touch screen) or
       "eclipse solar|annular|lunar". The picture and map buffers (270 KB, PSRAM) exist only while it is open.
UI-90  Two more critters visit as the octopus and the dinosaur do (UI-85, UI-85b: the same timer, quiet-map rules and
       painting; each visit is one of the four at random, a quarter each): a UFO (grey saucer 154 px wide, glass dome, chasing
       rim lights) that comes in by a random edge or corner, flies to hover right over something that is really on the map (the Sun,
       the Moon, a planet, the ISS or another satellite, one of the bright stars, or a constellation's figure) or over a cow
       that rises up from below the bottom edge first on a small grassy hill (a green mound with swaying blades in front of his hooves) and grazes there, head down, before the UFO comes in to hover over it (the hill sinks back after the UFO leaves); says a line, shines a pale green tractor beam straight down on it and, as
       the beam takes hold, lifts it up into the saucer: the object comes off the map at that moment (its object is hidden and the
       backdrop taken again, as the cat's targets are) and the UFO says a line and leaves by another edge or corner; the object is
       back when the visit ends. A star is not drawn while it is taken; a constellation's figure and name are not drawn. After the big blast the disc is black like the screen behind it, the rim ring included. The cow's own line ("Moooooo???") is in a bubble beside
       the beam, pointing at it.
       Each kind has its own lines ("Target locked: Mars." / "Beam me up, Scotty!", "Free satellite. No tracking fee." / "Beam me
       up, Sat... err, Scotty."); the last line is from a pool of eight ("Take me to your leader.", "We were never here."...).
       And a cat riding a comet (a rocky nucleus in a soft glow, no tail; the cat is
       orange with stripes, a pale belly and a waving tail, about 120 px long, standing on the nucleus): a visit of 11 to 15
       s. It comes in by a random edge or corner, hovers near it and fires 2 to 4 laser shots from its red eyes, a second
       apart ("pew pew"), each at a Sun, Moon, planet, the ISS or another satellite that is on the map; the target flashes,
       throws a ring and sparks and is gone from the map for the rest of the visit (its object is hidden and the backdrop
       taken again, as the dinosaur's meal is). Then it backs away, shrinking to a third of its size, charges a big shot at its
       eyes for a second and fires it at the middle of the sky disc: a white flash, a shock ring racing out over the rim,
       debris, the whole disc dark (a Death Star on a planet). The cat then flies off by the opposite edge or corner, the disc staying dark; two seconds after it is off the screen the disc fades back, with
       everything that was shot restored (the backdrop taken again with it): the cat has its victory. With nothing
       on the map to shoot it goes straight to the big shot. A tap ends the visit and puts everything back. Renders:
       docs/renders/ufo_strip.png, ufo_items.png, ufo.gif, cat_strip.png (four frames of the story on the real map with a
       Sun, a Moon and Mars that are shot, stay gone and come back; the host cannot hide a real map object or take the screen again) and cat.gif (the host test writes the frames to
       tools/host_test/out/renders/critter_*.ppm; CRITTER_GIF=1 adds the gifs' frames). The Octopus Visits switch turns all four kinds of visit off; the Play UFO Animation and Play Cat Animation
       buttons (web Animations group, HA) play one now. Debug: "anim ufo", "anim cat".
UI-91  An axolotl visits (a visit in five, with the dinosaur, octopus, UFO and cat; the Play Axolotl Animation button, web Animations group; debug "anim axo").
       It swims in from an edge or corner on a smooth curved path: it slows to a stop at each target, turns round (its body foreshortens through the turn) when it
       must, and beats its tail harder the faster it goes. Its body is a bendable spine, not a stiff piece: the head leads into a climb or a dive and each part behind
       it takes the heading the head had a moment earlier, so the tail trails along the path (a little wave runs through it as it swims). It picks 2 to 4 small things on the map (the ISS and satellites,
       bright stars; not the Sun, Moon, planets or constellations), nearest first, stalks each for half a second, lunges, gapes and sucks it into its mouth (the
       thing shrinks as it flies in), puffs its cheeks and blows bubbles. When it has eaten them all it swims off by another edge, and they regrow on the map
       with a sparkle only once it is off the screen. Its lines: before the first gulp ("Snack time.", "Is that a worm?", "Blub.") and as they regrow ("Regrows nicely.", "Don't worry, I can regrow
       that."); the bubble sits above its head (beside it if there is no room), at its calm course's height. It reuses the cat's map patches (a thing taken off, and
       put back, by copying a patch of the map), 24 fps on the unit (the visit's step is 25 ms for it, 50 ms for the others), 43 to 60 kpx a frame. Not eaten yet:
       a Starlink train's row of cars. Comps: docs/comps/axolotl_strip.png (poses and four colours), axolotl_visit_strip.png and axolotl_visit.gif (the planned visit
       on the real map; the host test with CRITTER_GIF=1).
UI-92  Audrey, a man-eating plant, visits (a visit in six; the Play Audrey Animation button, web Animations group; debug "anim audrey"). A pot sits at the foot of the screen
       (somewhere in its middle), cracked, with leaves, a stem and curling tentacles. Audrey grows out of it, then for each of 2 to 4 small things on the map within its reach
       (the ISS and satellites, bright stars; not the Sun, Moon, planets or constellations; none too near the pot), nearest first, it reaches its head over (turning round if
       the thing is on the other side), opens its mouth, slithers a long tongue out to it (the tongue waves, and goes still as it touches), takes it on the tongue's tip and
       reels it in (it shrinks as it goes), shuts its jaws and swallows (a lump runs down the stem). When it has eaten them all it settles, they regrow on the map with a
       sparkle, it says a line and sinks back into the pot. Lines before: "Feed me!", "Feed me, Seymour!", "I'm hungry. Feed me.", "Is that dinner?"; after: "Mmm. More.",
       "Burp. Pardon me.", "That was just a starter.", "Now we're talking." Its head is one round disc with the mouth cut out as a wedge from just behind its middle (lips on
       the wedge's edges, teeth along them), and the neck ends well inside the disc, so head and neck are one shape. 18 fps on the unit (the step is 25 ms), 100 kpx a frame:
       the redraw box is worked from what it paints (pot and tentacles, the stem with its leaves, the head, the tongue, the sparkles), and the host test checks that nothing
       is painted outside it, for it and the axolotl, over a whole visit (anything outside is clipped away and smears). Comps: docs/comps/audrey_strip.png, audrey_neck_closeup.png,
       audrey_anim_strip.png and audrey_anim.gif (tools/host_test/make_critter_comps.py after the host test with CRITTER_GIF=1).
UI-93  Starship catch (8.5 s; the Play Starship Catch Animation button, web Animations group only: internal, not in the API or Home Assistant; debug "anim catch"; plays by itself at the time of a catch-attempt event (UI-94)
       triggers it), after the real Flight 15 catch: a launch tower (a lattice column, 40 px wide) stands on the left of the sky disc on a pad, its carriage on the column and a
       beam out to the right at y=190 carrying the two orange arms (Mechazilla's chopsticks), hinged 52 px either side of where the ship will hang, always at the
       beam's height and swung wide: short stubs pointing at the viewer and spread outward. A Starship (34 px wide, 120 tall, stainless silver on the left, black heat shield on the
       right, aft flaps, forward flaps tucked up, catch pins 52 px under its tip) comes in tail-first from off the top right, away from the tower, tilted 26 degrees (nose to
       the right) on a diagonal, one fall that eases to nothing over 5.2 s (position = place + (138, -(y+190)) u^2, u the fraction of the time left), straightening as it goes and
       drifting sideways into its place beside the tower. Its exhaust is a thin, long pale pink-violet plume (three nested narrow triangles, 60 to 110 px, flickering softly, along the
       ship's axis). The arms start closing at 3.3 s while the ship is still slowing, sinking and drifting, and are shut by 5.2 s as it comes to rest (smoothstep): each an
       elbowed thick line (hinge, elbow, tip) drawn in front of the ship that wraps round its upper body and meets the other's tip at its front under the pins. The engines cut at
       5.4 s (plume dies in 0.25 s) and six large slow steam billows (the launch's unused ground-cloud discs) swell and thin round the arms for about 1.3 s, with a burst of 14
       puffs; the ship is held cradled in the wrapped arms to 8.5 s. Banner "Starship catch: Ship 42 caught by the tower" (SpaceX's first catch of an upper stage, Flight 15,
       14 Nov 2026), tap to skip, frame log. Tower, arms, ship and plume are one full-screen object drawing rectangles, triangles (the ship's parts, turned with its tilt) and
       thick lines (no pictures, no buffers); only the ship's and arms' boxes are invalidated; the steam is the shared smoke discs (UI-69i). Host test: CATCH_GIF=1 writes
       out/cgif frames.
UI-94  A Starship launch whose booster and/or ship the launch tower is to catch (Launch Library 2: the stage's landing type is
       "Return to Launch Site"; an ocean splashdown says "Ocean") says so on its details card: "Tower catch planned for the
       upper stage" (the ship only: a booster catch is not mentioned or animated). Read from the per-launch call that already fetches the webcast link (the filter
       adds the two stages' landing types), kept with the link for six hours; asked of Starships only, as a Falcon's
       "Return to Launch Site" is a landing pad.
       The catch itself is timed by Launch Library's own event "Starship Orbital Catch Attempt" (type Spacecraft Landing; its
       launch timeline carries the same moment, about 22.5 h after liftoff for Flight 15): when the event's time is exact the
       catch scene (UI-93) plays at that time, once, with the event's name on the banner (the scene shows a catch whether or
       not the attempt works, as the launch scene shows a liftoff), and the event is on the status line ahead of it like any
       space event (the Sky events switch). The time follows the launch's slips as Launch Library updates the event.
UI-89  A visible ISS pass that starts within 10 minutes or is under way is drawn on the map as its path (the selected pass's
       arc, with the rise dot), with nothing selected and the ISS alerts on. Selecting the ISS or Tiangong, or a Sun or Moon
       card, shows its own arc as before.
UI-88  A different alert on the status line (the rotation, a swipe) crossfades over 0.4 s: the old text and icon fade out as the new ones fade in; an alert
       that only updates its own text does not. The layer counts and the almanac lines crossfade the same way when they change. The status bar's clock fades out and back in over half a second when the minute changes (the new time arrives at the dark
       point), instead of switching at once.
UI-48b A total lunar eclipse is a Blood Moon, wherever on the Earth: the full Moon is named Blood Moon (over Harvest, Hunter's, Blue), the
       alert adds " - total lunar eclipse" (or ", not visible here"), and the eclipse alert reads "Blood Moon: total lunar eclipse ...".
UI-48c Tapping the full Moon alert opens a details card (AI_FULLMOON) titled with the Moon's name: when it is full, a sentence on
       where the name comes from (ev::full_moon_story: the 12 monthly names, Harvest, Hunter's, Blue and Blood), the eclipse's
       visibility for a Blood Moon, and a note for a supermoon. (It no longer selects the Moon.)
UI-48d The full Moon card has the Moon card's "Image" button (bottom left): the NASA Moon picture, fetched as the card opens.
UI-52  Tiangong (CSS Tianhe, NORAD 48274; Wentian and Mengtian dropped from the lists):
       elements fetched with the ISS (not cached; a failure other than 403/no network is
       retried hourly without a status error), position with the ISS job, passes with
       the ISS passes. Red space-station marker under the ISS, card (launched 29 Apr 2021,
       next pass, China flag), pass arc, list row while up, visible-pass alerts like the
       ISS. Its 41.5° orbit keeps it at or below the horizon north of about 61°.
UI-52b Show Space Stations (Settings > Satellites and Home Assistant, on by default): off, the
       ISS and Tiangong markers, their list rows and an open station card go; passes,
       the footer and alerts are unaffected (alerts have UI-41e).
UI-53  Time scrub: a long press on the map opens a panel over the footer (label, slider
       0-24 h in 10-minute steps, "Now"). Stars, constellations, planets, Sun, Moon and
       radiants are drawn at the chosen time; satellites, trails, trains and GEO dots
       are hidden; alerts, cards for the Sun/Moon and night mode stay on the present.
       "Now" or 90 s untouched closes it.
UI-54  Launches: Launch Library 2 (ll.thespacedevs.com 2.3.0, upcoming, 8, every 3 h; free
       tier 15 requests/hour), parsed with an ArduinoJson filter from a 400 KB PSRAM buffer:
       name, time (NET), status, pad latitude/longitude and location, rocket. Alerts (Sky
       events switch): a launch within 1,500 km from 24 h before ("Minotaur IV from
       Pacific Spaceport Complex in 5h 00m - look SSW"), any launch in its last hour
       ("Falcon 9 launches in 40 min - Cape Canaveral SFS"); flown ones are skipped. The
       list shows the next two in 48 h (rocket, bearing to the site, T-countdown). HA text
       sensor Next Launch. From 4.6.7 the alerts cover the next three launches within 3 days
       (Sky event switch): a launch within 1,500 km says which way to look ("Minotaur IV from
       Pacific Spaceport Complex in 2d 5h - look SSW"), others "Falcon 9 launches in 1d 3h -
       Vandenberg SFB".
UI-54a The launch list is kept in flash (skydata, one sector at 0x0F1000: magic, count,
       CRC, save time, up to 8 records) after every good download, and loaded when the net
       task starts: a reboot shows the launches at once, and the next download waits until
       the saved list is 3 h old. A night of reboots had used up the free tier ("launches:
       HTTP 429") and left the list empty while NROL-97 was 23 minutes out.
UI-54b Backup source: when Launch Library fails (HTTP 429, or no answer), RocketLaunch.Live's
       free feed (fdo.rocketlaunch.live/json/launches/next/5, no key). Names become
       "<vehicle> | <mission>"; time from t0, else win_open (both "2026-10-05T08:17Z"), else
       sort_date (status TBD); result 1/0/2+ = Success/Failure/Partial F, otherwise Go when
       the time is set. The feed has no pad coordinates, so known sites are looked up by
       location name (Cape Canaveral, Kennedy, Vandenberg, Starbase, Wallops, Pacific
       Spaceport/Kodiak, Mahia, Baikonur, Jiuquan, ...) for the nearby alert and bearing.
       Credited on the About page and in the README.
UI-54c Space events: Launch Library 2 events/upcoming (limit 10, list mode) every 6 h, kept in
       flash (skydata sector 0x0F2000, as UI-54a): name, type, date, date precision, the best
       video link (UI-80b). Within the hour before an ISS docking or undocking, and 20 min after,
       every 20 min instead (UI-69p; 3 of Launch Library's 15 calls an hour). Alerts
       (Sky event switch, space-station icon, 0x8FD3FF) for events with a time known to the
       hour or better within 3 days, up to two: "SpaceX Crew-12 Crew Dragon Undocking in
       2d 1h", "... now" for 10 min after.
UI-70  Time zone: Settings > Display, first row (above Time format; the other rows moved down
       42 px): "Time zone", earth icon, a dropdown (190,8 260x36, mono16, list up to 300 px).
       Choices: Auto (from HA), Hawaii, Alaska, Pacific, Mountain, Arizona, Central, Eastern,
       Atlantic, Newfoundland, UTC, London, Central Europe, Eastern Europe, Moscow, India,
       China, Japan, Sydney, Auckland. Saved with Save (Cancel leaves it). The template select
       Time Zone (restored across reboots) holds the choice and is in HA and the web page. The default
       is Alaska (a unit that never chose one). The zone built into the firmware (the `timezone`
       substitution) is Alaska too: it is in force only until Home Assistant's first sync. It MUST
       be set: with none, ESPHome bakes in the build machine's zone (UTC on GitHub Actions).
       sky_tz.h keeps pre-parsed POSIX rules for each (US: M3.2.0 / M11.1.0; EU: last Sunday
       of March / October; Sydney, Auckland: southern dates) and sets ESPHome's global zone.
       Auto leaves Home Assistant's zone (sent with every time sync, HA 2026.3+); a chosen
       zone is put back within 0.5 s after each sync, and going back to Auto restores HA's.
UI-55  Solar wind: NOAA SWPC json/rtsw rtsw_mag_1m and rtsw_wind_1m (newest first, a day
       each): the first 15 samples from the active spacecraft are read and the download
       is cut short; 15-minute means of Bz (GSM), Bt, speed, density, every 10 min. Early
       warning (Aurora alert switch, Sun below -12°, no aurora notice yet): Bz <= -10 nT,
       or <= -5 nT with 450 km/s or more. Sun card line, debug page line, HA sensors Solar
       Wind Bz and Solar Wind Speed.
UI-56  Deep-sky objects (ev::DSO, 12: M31, M33, M45, M42, Double Cluster, M44, M13, M81,
       M51, M57, M27, M8): a small ring and the catalogue name with the star layer; a tap
       opens a card (type, magnitude, distance, constellation, one fact).
UI-57  Find: a button at the bottom right of every details card opens a full-screen
       pointer (LVGL top layer): Close top right; an arrow turned by the object's azimuth
       minus the heading (the compass at 5 Hz, true north; without one the map heading),
       green within 8°; "Turn left/right N°" or "Straight ahead"; "Look up N°", "Straight
       up", or "Below the horizon". Targets are recomputed each update (satellites from
       their markers).
UI-58  Aurora chance: NOAA SWPC json/ovation_aurora_latest.json (OVATION, 1-degree grid,
       [lon, lat, %] ordered by longitude; ~0.9 MB streamed, cut short once past the
       observer's longitudes, so ~60% is read). Schedule: UI-58a. "Here" is interpolated between the four cells around
       the observer; "in view" is the most within 800 km (ties: the nearest), with its
       bearing. Shown when under 2 h old: Sun card "Aurora chance 12% overhead, 40% low N"
       (the second part only when it adds 3 points or more), debug line, HA sensors
       Aurora Chance and Aurora Chance In View (%). While dark (Sun below -12°) the
       nowcast can raise the aurora notice (in view >= 10%: possible; overhead >= 30% or
       in view >= 50%: likely), never lower the Kp outlook; the alert then reads
       "Aurora likely now - <chance>".
UI-58a OVATION schedule (net task, checked on each element pass, 5 min): never while
       the Sun is above -6° (sensors unknown, card line hidden). After dark: "active"
       when a solar wind warning is on (UI-55 rule, net::wind_warns), or Kp in the
       interval under way or the next reaches the gate ((67.5 - geomagnetic lat) / 2,
       where the outlook reaches "low in north"; 2.6 at 62.4°), or the last nowcast
       had >= 5% overhead or >= 10% in view; active: every 15 min, quiet: every 75 min;
       a quiet-to-active change downloads at once (the wind warning leads the aurora by
       30-60 min). A nowcast counts for 2 h. Typical quiet winter month ~250 MB.
UI-59  The Sun now: "Sun image" (bottom left of the Sun card; Find stays bottom right)
       opens a full-screen picture: title, Close top right, 360 px image, captions
       ("GOES-19 SUVI, 30.4 nm ultraviolet" / "Taken 19:04, 12m ago"). Source: the last
       frame in products/animations/suvi-primary-304.json (its file name gives the time
       and satellite), else images/.../304/latest.png. The net task (JOB_SUNIMG) streams
       the 1280 px RGBA PNG (~1.1 MB) through tracker-common tracker_png.h: ROM tinfl inflate, row filters,
       the middle 3/4 (the disc fills the view, the burnt-in label drops out) box-averaged
       into RGB565 in PSRAM; the loop copies it under the mutex. Requested when the Sun
       card opens and while the picture is open, at most every 10 min (90 s after a
       failure); an unchanged frame is not downloaded again. "Downloading..." until the
       first picture; errors in plain words.
UI-59a Picture progress: http_stream reports bytes read and Content-Length (net::img_bytes,
       img_total, with img_stage LIST / DOWNLOAD / DECODE and img_stage_kind) for the
       picture job only. Until the first picture: message, "46%  -  520 of 1124 KB" and a
       300x10 bar (orange on navy) under it; with a picture showing, the caption ends
       "- updating 26%". Without a Content-Length only KB are shown.
UI-60  The Moon now: "Moon image" (bottom left of the Moon card; the same button as the
       Sun's, relabelled) opens the picture screen with "The Moon now". Source: NASA SVS's
       Moon Phase and Libration set for the year (the frames Dial-A-Moon showed), the frame of
       the UTC hour (UI-60c), south-up when the observer is south of the equator: the 730 px
       baseline JPEG (~110 KB, into a 256 KB PSRAM buffer). A rendering from LRO maps for that hour
       as seen from Earth's centre (no camera photographs the Moon continuously). Decoded
       by the ROM's TJpgDec (tracker-common tracker_jpg.h, host tests: ChaN's later release from LVGL) at
       full size, averaged 2x2 to 365 px and cropped to 360. Captions: "94% lit, 17.7
       days old, 372,667 km away" / "NASA Dial-A-Moon for 20:00, north up". Same request
       rules as the Sun (10 min, 90 s after a failure); the same hour is not fetched twice.
UI-60c NASA retired the Dial-A-Moon API (svs.gsfc.nasa.gov/api/dialamoon) in December 2026: it redirects to
       the SVS home page, and the year's hourly table (mooninfo_YYYY.json) is gone with it. The frame is fetched
       straight from https://assets.science.nasa.gov/content/dam/science/cds/svs/a000000/a00NN00/a00NNNN/frames/
       730x730_1x1_30p.jpg/_jcr_content/items/moon.FFFF.jpg, NNNN the year's set (north-up or south-up) and FFFF the
       hour of the year + 1 (frame 1 is 1 January 00:00 UT; 8760 frames, 8784 in a leap year). Sets built in:
       2026 5587 / 5588, 2027 5691 / 5692. Another year's set is read from NASA's page for the other set
       (science.nasa.gov/svs/moon-phase-and-libration-YYYY, "-south-up" for the south set), which links it as
       '<a href="https://svs.gsfc.nasa.gov/NNNN">north-up version' (or "south-up version"); the page (~420 KB) is
       streamed and scanned, not kept; a year not found says "NASA has no Moon pictures for YYYY yet" and is asked
       for again after an hour. The caption's phase (% lit), age (since the last new Moon) and distance (geocentric)
       are computed (sky_math.h), not NASA's.
UI-59b Picture tabs: Sun (72), Moon (72), Planets (104) and Alaska (80) along
       the top at y 10, 36 high; the one showing is navy with orange text; Close stays at 376,10.
       ALASKA tab (the old UAF tab, renamed): the same layout as Planets, with a strip of two big chips (130x62)
       at y 410: Poker Flat (the UAF all-sky camera, an aurora icon) and NOAA <region> (GOES's picture of the
       region, a satellite icon; only where a region covers the place); both pictures are 300 px, decoded straight
       to that size. The Earth tab has no Globe | region buttons any more (the region is on the Alaska tab).
       A tab switches in place. Planets opens the last planet or Earth looked at (a planet's
       card opens that planet). On the Planets tab the picture is 300 px square, centred at y 196,
       and NOTHING IS SCALED ON THE DEVICE: the planet photos (sky_photos.h, tools/prescale_photos.py)
       and the Uranus, Neptune, Pluto and Blue Marble pictures (sky_photos_outer.h,
       tools/gen_outer_photos.py) are made at that size, and the Earth and region pictures are decoded
       from NOAA's JPEG straight to 300 px (LVGL's own scaling of an RGB565 picture draws nothing on
       this build: it needs RGB565A8 drawing). Under the picture, 4 px clear of it: the caption (y 365: the name and its
       facts) and the picture's source under it (y 383, dim: the photo's credit; for Earth "NOAA
       GOES-18 GeoColor..."), the tab's own controls at y 386 (24 px high: Mercury, Venus, Mars: Tonight's phase) and a strip of nine chips at y 410 (52x66, the name 4 px lower under its picture; one px
       apart): Mercury, Venus, Earth, Mars, Jupiter, Saturn, Uranus, Neptune, Pluto, each with its
       40 px picture and name; the one showing has an orange rim. Tap one to see it. Uranus, Neptune
       and Pluto are pictures only: no orbit data, so no map marker, no phase and no position; the
       caption is just the name. Earth shows the built-in Blue Marble (NASA Apollo 17, 1972) until
       its first GOES picture is in, with "Earth: the Blue Marble, getting the latest picture: 39%"
       where the picture's time goes later; later opens show the last picture at once, "updating"
       while the next one comes.
UI-59c (removed in 4.6.31: the picture before and the < > buttons, with UI-59d's fetching of
       earlier frames; the viewer shows the latest picture only.) Earth/region frames are named
       by scan start (.../GEOCOLOR/YYYYDDDHHMM_GOES18-ABI-ak-GEOCOLOR-500x500.jpg); the newest is
       found stepping back from the current 10 minutes (a frame appears ~10-15 min after its
       scan); a frame already showing is not fetched again.
UI-59f Live pictures (Sun, Moon, Earth, region) appear as they download, top down: each output
       row is finished (and given its UI-62b round edge, row by row) as soon as all of its source
       rows are in, so every row shown is final. Below the rows done: the picture showing (or the
       page colour for a first one); the viewer redraws them 4 times a second (img_prog_rows),
       and keeps showing the work buffer until the loop has copied the finished picture. The Sun's
       PNG decoder reports rows (on_row); the JPEGs (Moon 2:1, Earth/region box filter, rows
       finished per row of MCU blocks) are decoded by a short-lived "jpgdec" task on core 0 that
       reads the download buffer as it fills (waiting at its end), started once the first bytes
       are a JPEG (a 404 page never starts it); a failed download stops it. Host tests: the streamed result equals decoding at the end,
       rows come top down and none changes after it is reported. Comp:
       docs/comps/progressive_pictures.png.
UI-59e Picture memory: one IMG_PX^2 RGB565 work buffer (img_work_buf) for every picture;
       img_work_owner (the kind, or -1) marks its pixels until the loop copies them, and the
       task waits for it to be free (up to 3 s) before decoding. The latest picture of each
       live kind is kept (live.img_px): at most 4 + 1 picture buffers (~1.3 MB).
UI-61  Planets drawn (sky_pview.h), redrawn each minute: phase angle and bright-limb
       position angle from the Sun; pole position angle and the Earth's planetocentric
       latitude from the IAU pole directions (Saturn's ring tilt B); flattening; Lambert
       shading with limb darkening, 2x2 samples per pixel. Jupiter: belts by latitude and a
       strip below with the planet and Io, Europa, Ganymede, Callisto at their true offsets
       (Meeus ch. 44; hidden when behind the disc, dark when crossing it), lettered I E G
       C, with E and W at the ends. Saturn: C, B, A rings and the Cassini division, the far
       half hidden by the disc. Mars: polar caps. North up, east left. Checked against
       PyEphem: lit fraction 0.0001, size 0.1%, ring tilt 0.2 deg, moons 0.15 Jupiter radii.
UI-61a Planet photos (Wikimedia Commons, User-Agent "SkyTracker/4.5 (ESPHome display)",
       fetched once per planet, 90 s after a failure): Mercury NASA MESSENGER, Venus NASA
       Mariner 10, Mars ESA Rosetta, Jupiter NASA Hubble, Saturn NASA Cassini. Box-filtered
       to 360 wide (Jupiter 260 at the top, its moon strip below; Saturn letterboxed).
       Each minute: the disc is found by brightness and tonight's terminator shaded on
       (Mercury, Venus, Mars; same Lambert law as UI-61), black lifted to the page colour.
       The credit sits top left of the picture (64,52, dim): "NASA Mariner 10", Saturn
       "NASA Cassini, 2004" (its ring tilt then). No photo: drawn (UI-61), credit reads
       "Photo unavailable: drawn".
UI-61c Photo store: the 192 KB of the skydata partition between region A and the hold
       sector (0x0C0000-0x0F0000). A directory sector (magic "SKYP", per planet: offset,
       length, CRC32 and an FNV hash of the Wikimedia path; its own CRC; written last) and
       the JPEGs appended after it on 4 KB boundaries (~165 KB for all five). planet_image()
       reads the saved copy first and downloads only when there is none (or its path
       changed); a download that decodes is saved. When the next photo will not fit, the
       store restarts empty with that one.
UI-61d Built-in photos: sky_photos.h holds the five Wikimedia Commons JPEGs (Mercury 54 KB,
       Venus 16, Mars 31, Jupiter 41, Saturn 11) as byte arrays with their credits. It was
       generated in the browser straight into the Builder; the copy beside the sources here
       is a HOST TEST STUB (synthetic pictures) and must never be uploaded. planet_image()
       decodes from flash; JOB_PLANETIMG runs without a network. (Replaces UI-61c.)
UI-61e Display-size photos: sky_photos.h stores each photo scaled in the browser to its place
       in the square (Mercury, Venus, Mars 360x360; Jupiter 260x260 at the top; Saturn
       360x184), baseline JPEG q0.92, ~92 KB in all, with w and h. planet_photo_ready() decodes
       it 1:1 (skyjpg::decode_copy, its own work area) straight into planet_src on the loop
       when the view opens (a few tens of ms); the last one decoded is kept.
UI-61f Photo phase shading covers the whole image: pixels outside the disc found by the
       brightness threshold are shaded as the limb in their direction (unit vector, no depth),
       so the photo's soft edge and glow on the night side go dark with it; the lit side keeps
       its glow.
UI-61b (removed in 4.6.15: Photo | Drawn buttons; see UI-61g.)
UI-61g "Tonight's phase": an LVGL switch (56x28, theme look as on the settings page) at
       408,442 with its label to the left, on Mercury, Venus and Mars only; on (default) the
       photo is shaded for tonight's phase (UI-61a/f), off it shows the whole lit disc. Kept
       between opens (sat::planet_phase), redrawn at once. The drawn planet (UI-61) is shown
       only when no photo can be had.
UI-62  The Earth: NOAA STAR CDN GOES18 or GOES19 ABI/FD/GEOCOLOR/678x678.jpg (~450 KB,
       every 10 min), the satellite nearer the observer's longitude (137.0 W / 75.2 W).
       The Last-Modified header dates it; an unchanged frame is dropped after the headers.
       TJpgDec output is box-filtered 678 -> 360 (tracker-common tracker_jpg.h decode_fit, 777 KB PSRAM sums).
       Captions: "GOES-18 GeoColor: day in colour, night lights" / "Taken 12:50, 8m ago".
UI-62a Region: NOAA STAR GeoColor sectors (net::region_for: ak 500 px; hi, pnw, psw, nr, sr,
       umv, smv, cgl, ne, se, pr 600 px), the first box holding the observer; none: the
       globe only. Label strip cropped (top 96.5%, centred square). Under the Earth picture
       Globe | <region> buttons (128x32 at y 442) replace the second caption line; the
       choice is remembered (region first). Captions "Alaska: GOES-18 12:50, 8m ago".
UI-62b Round mask (net::round_mask) after decoding: pixels brightened to at least the page
       colour 0x070B18, then smoothstep to it between r0 and r1 from the centre: Sun
       158-178 (prominences kept), Moon 166-180, globe 176-180 (the corner label goes);
       regions keep their square. Planets are drawn on the same colour.
UI-63  Comets (sky_comets.h). Data: JPL SBDB query API (ssd-api.jpl.nasa.gov/sbdb_query.api,
       fields full_name,e,q,tp,om,w,i,M1,K1, sb-kind=c, sb-cdata {"AND":["q|LT|4","M1|DF",
       "tp|RG|<now-300 d>|<now+500 d>"]}; ~40 rows, ~4 KB; values are strings), once a day
       (an hour after a failure), into live.comets (at most 80). Positions: two-body motion in
       universal variables from perihelion (Stumpff functions, Laguerre-Conway), J2000 ecliptic
       to RA/Dec of date as UI-40; checked against PyEphem: 0.016 deg (NEOWISE 2020,
       Tsuchinshan-ATLAS 2024, 12P 2024, the 38 current rows). Magnitude M1 + 5 log D +
       K1 log r. Every 30 s the MAX_COMETS (4) brightest at magnitude 6.5 or brighter are
       drawn while up: a 6 px head (C_COMET #A8F0E0, soft glow), the name tag on the side away
       from the tail (the discoverer's name; a survey name such as PANSTARRS or ATLAS keeps
       the designation, "C/2025 R3"), and a tail drawn by the disc under every marker: toward
       the point 0.1 AU further from the Sun, 12-44 px by brightness, foreshortened by its
       apparent length against side-on, five fading segments 4 to 2 px wide. Tap: card
       (title the full name; Az/El, "visible now"; magnitude with naked eye / binoculars /
       telescope; distance from the Sun and from us; perihelion date and distance; period or
       "One pass"), Find. List: after the planets, meteor icon, "CM", "mag 5.2". Alert (Sky
       Event Alerts): magnitude 6 or brighter, 10 deg up, Sun below -9 deg: "Comet Lemmon
       visible - mag 5.2, WNW 20 deg up". Switch Show Comets (default on). MDI has no comet
       glyph: mdi:meteor stands in.
UI-64  Milky Way (sky_mw.h from gen_mw.py: d3-celestial mw.json's five outlines filled by
       even-odd crossings along meridians, summed, Gaussian 0.8 deg, 0..255 on a 1-degree
       RA/Dec grid, 64.8 KB of flash). Each 2x2 block of the disc keeps its hour angle and
       Dec (PSRAM, recomputed when the heading or location changes) and a horizon fade (a
       quarter at 0 deg, full from 15 deg); each star period (UI-21) the blocks are shaded
       from the grid (bilinear) at RA = LST - h into 5 shades of C_MW #B4C4F0 over SKY_BG
       (18/30/42/56/72 of 255) and kept as runs per 2-px band (~300); the disc draws them first,
       under the aurora glow, figures and stars. Shown with the star layer; switch Show Milky
       Way (default on). Settings, Celestial tab: a row at y 328, Milky Way (blur-radial)
       left, Comets (meteor) right; the panel is 380 high.
UI-16b Row icons (4.5.38): every row of the Display and Location tabs has an MDI icon
       (mdi_card20) at x 128, 2 px above its label, as on the Celestial tab: Time format
       clock-outline, Brightness brightness-6 and Auto bright brightness-auto (#FFD54A),
       Miles map-marker-distance, Night mode weather-night (#FF6B6B); Heading compass-rose,
       Coordinates crosshairs-gps, Latitude latitude, Longitude longitude (#7EE0B0), Compass
       compass-outline (#A8D8FF elsewhere).
UI-65  Logo (sky_logo.svg, a detailed redraw of the web page's header logo, NET-10a: a
       deep-blue sky disc with azimuth rings, stars and a faint Milky Way band, a dotted
       orbit, a satellite with gold body and blue panels, and a glowing Sun, in a blue rim).
       tools/gen_logo.py renders it to 200x200 RGB565A8, raw-deflates and base64s it into
       sky_logo.h (~20 KB); sky_about.h inflates it once into PSRAM (120 KB) with the ROM's
       tinfl and box-filters smaller copies (LVGL's own scaling garbles RGB565A8). Shown at
       200 px on the boot page and 112 px on About.
UI-66  Firmware from a microSD card (sky_sdfw.h). The TF slot is wired for SPI with CS on
       GPIO42, which carries the GPS (HW-8), so the card runs in SD 1-bit mode: CLK 48,
       CMD 47, DAT0 41; DAT3 (= GPIO42) is never driven, so the GPS keeps working. CLK 48
       and CMD 47 are also the panel's 3-wire init lines: card traffic while the panel runs
       turns the whole screen red (4.6.0/4.6.1, which probed every 5 s; holding the panel CS
       high did not stop it). So the card is looked at once per boot, in on_boot priority
       1100 before the panel's software reset and init (boot_probe): mount FAT (fatfs, sdmmc,
       esp_driver_sdmmc and wear_levelling re-included in the IDF build, long names on,
       VFS directories on), find sky-tracker-esp32s3.ota.bin (the release asset's name) in the root (any case;
       its version is read from the app descriptor, 48 bytes in, which the build fills with fw_version; older images: from the "Project <name> version <ver>" text in the first 256 KB), check the image header (0xE9, ESP32-S3,
       app descriptor of the same project, not the running build's ELF SHA-256), unmount.
       Then a modal over everything (lv_layer_top, screen dimmed): "Firmware update",
       "On the card: <ver>", "Installed: <ver>", the file name; Not now / Update. Not now
       (or Close after a failure) holds until the next boot. Update (JOB_SDFLASH): esp_ota_begin for the file's
       size, 4 KB reads written to the other OTA slot, esp_ota_end (checks the image),
       boot slot switched; "Updating firmware" with a bar and "45%  -  1.0 of 2.2 MB",
       "Keep the card in and the power on"; then "Update installed / Restarting with
       <ver>" and a restart 1.5 s later (the restart also re-inits the panel after the
       copy's card traffic, which may tint the progress screen red). Failures say why ("The card could not be read",
       "The file is damaged", ...) and keep the running firmware.
UI-67  About page (Settings > About, a button lower right in place of the version; Close
       at 376,4 returns to Settings): the logo (112 px), "Sky Tracker", "Version <ver>",
       "by Dan Morphis", "ESPHome <ver>, built <date>"; THIS DEVICE (name and IP, Wi-Fi
       and signal, MAC, uptime as "3h 12m", refreshed each second while shown); DATA FROM
       (CelesTrak, NOAA SWPC, NOAA GOES-19/18, NASA SVS, NASA JPL, The Space Devs, NASA
       via Wikimedia); a footer naming the microSD update file.
UI-68  Internet updates (tracker-common tracker_update.h, shared with f1-tracker; sky_update.h holds NET-14): ESPHome's http_request update entity reads
       manifest.json from GitHub Pages (built by the Firmware workflow for each release);
       first check 3 min after boot, then hourly. Settings > Upgrade Check checks now: "Checking",
       "Up to date" / "Update available" (Not now, Update), download progress, or "Couldn't
       check". A version found by the hourly check shows the update icon (UI-68a). Only a NEWER version counts (numeric compare, "4.6.10" > "4.6.9"):
       ESPHome reports any difference as available, an older release included: the Firmware entity itself (web page, HA) is
       put back to "no update" within a second of a check that found an older or equal version (4.6.45, tracker-common
       v0.4.6; a dev build ahead of the published release showed UPDATE AVAILABLE).
UI-68a The hourly check never opens anything by itself. While a newer version is waiting
       (and nothing is installing), an update icon (LV_SYMBOL_DOWNLOAD, montserrat_28,
       0xFFB547) shows on the map page beside the gear (BOTTOM_RIGHT -50,-2, 46x46); tapping
       it opens the Update available prompt. Not now closes the prompt; the icon stays until
       the update is installed. Settings > Upgrade Check still checks and shows the result. http_request OTA installs it. All mbedTLS memory comes from PSRAM
       (CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC): from internal RAM the check's TLS session never
       fit beside sat_net's kept one (4.6.4 tried malloc, which was not enough).
UI-68b Upgrade Check button (web UI System group, weight 2, and HA, config category): runs the
       Firmware update entity's check quietly (no prompt on the display); the result shows on
       the web Firmware row and as the update icon beside the gear (UI-68a).
UI-69  Launch animation (sky_rocket.h): at a launch's T-0 (status not flown/scrubbed, within
       2 min after NET) a cartoon rocket lifts off at 140,400 with a pad cloud, climbs on
       x = 140 + 380 u^1.6, y = 400 - 470 u + 110 u^2 (u 0..1 over 4.5 s, rotated along the
       path, flame flickering), leaves a trail of up to 32 fading smoke puffs (the ground cloud: 6 round billows,
       PAD_BILLOWS, bursting out sideways from the pad, easing out, drifting outward and
       thinning by u = 0.75) and exits past
       the upper right. Banner 360x46 at 60,424 (0x0E1836, 2 px 0x2D5BD0 border, radius 10)
       (taller, growing upward, for a name that wraps to two lines; dots after two)
       with the mission ("Falcon 9 · Starlink Group 12-7", mono18, white), text centred
       both ways (dropped a third of the descent so caps sit in the middle). Once per launch
       (name + NET); waits while a full-screen view or prompt is open; a tap skips it. On
       lv_layer_top, deleted when done. Launch Animation switch (on by default) and Play
       Launch Animation button in HA and the web page.
UI-69a Launch animation smoothness: frame() runs on the display's LV_EVENT_REFR_START (the
       moved objects re-arm the next refresh; a 40 ms timer only covers a gap with no
       refresh). Each puff and the pad cloud change only when their age crosses a 0.04 DUR
       step, so the number of dirty areas per frame stays well under LVGL's 32 (past that
       a frame redraws the whole screen).
UI-69e Smoke is drawn opaque (PERF-9): each puff and billow is a round lv_obj, bg_opa COVER,
       coloured mix(smoke colour, background, strength), the background being SKY_BG when its
       centre is inside the sky disc (centre 240,242, radius 184) and PAGE_BG outside. Fading
       is a colour step toward the background. (UI-69d's translucent soft images, 4.6.11, ran at
       3-5 fps on the unit.) After each animation the frame count, rate and longest gap between
       refreshes are logged (INFO, tag rocket).
UI-69f Undocking animation: at the time of a Launch Library event whose type contains
       "Undocking" and whose location is the International Space Station (EventRec.iss, from
       the list's "location" string; exact times only, within 2 min after), once per event: the
       station from above as opaque rectangles (ISS_SHAPE: truss, eight solar arrays, two
       radiators, the module stack with two nodes, the Russian segment and its arrays) and a
       capsule image (26x40, trunk, heat shield, white body, docking adapter) nose-down at the
       forward port (240,176). At 1 s the hooks let go: four thruster puffs, then a pair every
       0.5 s for 2 s (opaque discs fading toward the sky colour, hidden below strength 60); the
       capsule backs away up and slightly right (4u + 9u^2 px, u in s since release) and leaves
       the screen; 6 s in all. Same banner, tap to skip, Launch Animation switch and frame log.
       Play Undocking Animation button (web Animations group, weight 8, and HA): the next ISS
       undocking's name, or "Undocking from the ISS".
UI-69p Docking animation: at the time of a Launch Library event whose type is "Docking" (not
       "Undocking") at the International Space Station (exact times only, within 2 min after),
       once per event: the same station and capsule as UI-69f, run the other way. The capsule
       comes in from off the top of the screen along the undocking's path reversed (x = port -
       13 + 3u^2, y = port - 40 - (4u + 9u^2), u the seconds to contact, so 4 + 18u px/s: fast
       far out, 4 px/s at the port), a pair of braking puffs at its nose every 0.6 s on the way
       in; contact at 5 s with a burst of four as the hooks close; it sits docked to 7.5 s. Banner
       "Docking at the ISS" (or the event's name), tap to skip, Launch Animation switch, frame
       log. Play Docking Animation button (web Animations group, weight 9, and HA; Splashdown 10,
       Dinosaur 11). Accuracy: a docking or undocking slips by minutes on the day, so within the
       hour before one (and 20 min after) the events list is fetched every 20 min (UI-54c).
UI-69q The capsule of the docking and undocking animations is drawn four times (capsule_buf[0..3], one row taller), each a quarter
       pixel lower than the last; place_capsule() picks the copy for the nearest quarter pixel of y. Its slow stretches (4 px/s at
       contact, and just after release) then move in quarter-pixel steps instead of one jump of a pixel every 170 ms. Four more
       picture jobs at boot (pic_jobs sized for them).
UI-69g Frame profile, logged at INFO after each animation: per refresh, average and maximum of
       the refresh itself (LV_EVENT_REFR_START to REFR_READY) and its flush part (FLUSH_START to
       FLUSH_FINISH, with the number of flushed chunks), the main-loop time between refreshes,
       the animation's own code, and the invalidated pixels.
UI-69b While the launch animation plays, sat::tick() returns at once (no propagation, marker
       moves, sky layers or data drain); the first tick after it ends redraws for the
       current time.
UI-69c Flame flicker: FLAMES = 5 pre-drawn flames (length 0.8..1.3, width 0.92..1.10, tip
       lean -0.06..+0.05 body widths; outer orange, inner yellow, white core), shown in the
       irregular FLAME_SEQ order, one every 45 ms.
UI-69i The smoke (ground cloud, then the trail or thruster puffs) is one non-clickable 480x480
       object on the top layer, above the ISS and under the rocket and banner, drawing its
       discs in LV_EVENT_DRAW_MAIN (opaque, pre-mixed colours, PERF-9). A disc that changes
       invalidates its old and new areas only; discs outside the area being redrawn are skipped.
UI-69j The ground cloud fades from 15% of the climb (PAD_FADE) and is gone at 35% (PAD_END).
UI-68b The internet install (http_request OTA) downloads and writes in one blocking call on
       the main loop, so no LVGL timer runs: its on_begin/on_progress/on_end/on_error hooks
       update the "Updating firmware" screen (bar and percentage every 2%) and call
       lv_refr_now(). An install started from the web page or HA opens that screen too.
UI-69k At the end of setup, with Launch Animation on, the launch plays once over the boot
       (Wi-Fi status) screen: no banner, and the smoke translucent (true colours at the
       puff's strength) so the logo and text show through as it thins; on the map the smoke
       stays opaque and pre-mixed (PERF-9). A switch to the map mid-flight lets it finish.
UI-69m Splashdown (7 s, with Launch Animation on, at a splashdown's time, or the Play Splashdown
       Animation button): an ocean band across the bottom of the sky disc (drawn once, clipped to
       the disc), a capsule on four orange-and-white mains falling steadily with a slow sway, a
       burst of spray at 4.2 s, the chutes released downwind, the capsule bobbing with the water
       line over its base. The sea rises into view over the first 1.3 s (its clip grows up from
       the bottom; a surface line follows the disc's chord). Each splashdown has its own landing
       spot (within 60 px of the centre), sway (3-12 px, 0.9-2 rad/s, random phase) and chute
       drift direction. Pictures 4x4 supersampled (UI-69n).
       The chutes flutter: the set swings about the capsule's nose (two unrelated swings, up to
       about 7 degrees) and breathes (wide and flat, then tall and narrow). At the water the
       capsule lets go (0.15 s after the splash): the freed chutes lift a little on the wind,
       drift off with the wind dying down, deflate into a slumped heap that keeps a rounded top
       (a second, smaller lump beside each, not a flat sheet), tip over (34 degrees) and settle on
       the sea, then sink (hidden) 1.9 s after release.
UI-69o While an animation plays (not on the boot screen) the screen is snapshotted (RGB565, 450 KB)
       and drawn as an opaque child of the active screen, so LVGL stops there instead of redrawing
       the map under every dirty area (it only culls on the screen, not on lv_layer_top). The map is
       frozen anyway (UI-69b). Without the memory the animation draws over the live map. If the
       page changes under it the animation stops. Needs LV_USE_SNAPSHOT (a define in
       platformio_options build_flags, as LV_USE_QRCODE). Measured on the unit with the same
       buttons: launch 15.0 fps, refresh 52 ms (was) -> 21.2 fps, 31 ms; splashdown 18.2 -> 27.0
       fps; undocking 27.8 -> 30.8 fps. From plane-tracker's plane_anim.h.
BOOT-2 The boot screen (wifi_page: logo, "Loading") is drawn with lv_refr_now() at the start of
       the start-up lambda, before the slow work (marker pools, cache, data task); LVGL draws
       nothing on its own until setup ends. The title reads "Loading" until start-up is done,
       then "Connecting to Wi-Fi" (and the usual Wi-Fi status). The backlight is set there too
       (the restored level, gamma applied): the light writes its output only from loop(), so
       the panel stayed dark until setup ended.
BOOT-3 The marker pools (UI-14: 200 Starlink, 72 satellites, ~800 LVGL objects) are made after
       setup by a 10 ms LVGL timer, up to 12 ms a call; until full a pool is just shorter.
       ui_build keeps their place among the sky's children (pool_at): Starlink dots, satellite
       dots, satellite tags, under the ISS. Measured: setup ends at 2.6 s (was 6.5 s), the
       pools take 0.3 s.
UI-69n The animation pictures (5 rocket flames, two capsules, the chutes, the sea) are drawn after
       setup, by a 25 ms LVGL timer spending up to 10 ms a call, so the display starts without
       them (drawn in setup they kept it dark ~2.7 s). No scene plays until they are ready; a boot
       launch asked for meanwhile plays then, if within 30 s of the request.
UI-69h Load probes in the animation log: a 100,000-step integer loop and a 64 KB PSRAM read
       (one byte per cache line), timed before the animation and 2 s into it; and each smoke
       update's LVGL calls (size, position, colour, show) averaged.
UI-41i Two-line alerts clear the sky disc: alert text at status y - 1 (was + 3), line spacing
       -3 px (mono15 lines 17 px apart, icon centred on that pitch); sky_box at y 62 (was 58;
       the rocket scenes' MAP_CY follows); the alert tap zone 400 x 60. Comp:
       docs/comps/alert_two_lines.png (device fonts and metrics).
UI-41a Switches Aurora Alerts (mdi:aurora), Planet Alerts (mdi:orbit) and Sky Event Alerts
       (mdi:weather-night; UI-41b, UI-47..51, 4.5.15), default on,
       in the Celestial settings tab (with the aurora glyph and alignment picture)
       and the web Celestial section. Aurora Alerts off drops the aurora alert and
       the horizon glow; Planet Alerts off drops visible-planet and alignment
       alerts (the planets stay on the map). sat::set_alerts(aurora, planet).
UI-42  Starlink trains: 4 or more Starlink from one launch (launch key from the
       designator, YY*1000 + launch number, kept in SlElem/SatRec) in view, each
       within 40 px of the next along the line, found on each Starlink restyle. A
       faint line joins the cars (drawn with the overlays) and a "Starlink train"
       tag sits beside the first; at most two trains.
UI-43  Horizon: markers below 10° elevation are drawn at 55 % over the sky colour
       and lose their name tags (debris icons dim too); the colour is re-applied only
       when a marker crosses 10°.
UI-44  Auto Brightness (switch, default off; Display tab "Auto bright"): the
       Backlight value / settings slider is the daytime level (bright_day, restored);
       every 30 s the backlight is set to it x factor, factor 1 with the Sun above
       +5°, falling linearly to 0.25 at -8°, 3 s transition. Paused while the settings
       page is open (the slider applies live) and while the light is off.
UI-45  Night Mode (switch, default off; Display tab): after civil dusk (Sun below
       -6°) the whole screen is drawn in red: a LV_EVENT_FLUSH_START display callback
       converts each flushed RGB565 area to its luma in the red channel. Switching on
       or off invalidates the screen.
UI-39  LEO cone: the Starlink layer is drawn, counted and listed only within this
       many degrees of overhead (elevation >= 90 - cone). 15-90 in 5° steps; default
       80 (the starlink_radius substitution). Set from the Celestial tab's slider
       (readout snapped to 5°, applied on Save) or the LEO Cone number entity (web
       Satellites group); restored at boot. A change restyles the layer at once from
       the whole-sky list (DATA-3) and starts a fresh scan. At wide cones the
       200-marker pool (UI-14) keeps the highest; the rest are counted and logged.
       Other LEO satellites are not limited by the cone.
UI-46  Constellation cards: a tap on a shown constellation name tag (6 px margin), when
       no satellite, Sun, Moon or planet is nearer, opens a card: Az/El of the name
       position, what the name means and its story, the brightest star, one thing to
       look for (sky_lore.h, all 46 rank 1-2 names), star-four-points icon; title in
       0xB8C4F0. No ring; the card sits on the half away from the tag.
UI-46b While a constellation's card is open its figure is drawn again over the others on the map,
       3 px, in 0xFFC857 (its polylines are the run of sky::FIG starting after those of the names
       before it; each name's polyline count is the first byte of its CFIG record). It goes back when the
       card closes. The card sits on the half of the disc with less of the figure.
UI-46d The figures, the lit constellation, the stars and the pass arc and trails are drawn by their own
       object, above the rings and the cross lines (the sky disc's own drawing comes before all its
       children: the rings and lines were drawn over the figures and the highlight), and below the name
       tags, the Sun, Moon, planets and markers.
UI-46c A touch on a constellation's figure (within 9 px of one of its lines) opens its card, as its name tag
       does, when nothing nearer was hit (a satellite, planet, star, name tag win). Only while the map shows
       stars. A touch that finds no figure flips the page as before.
UI-50b A star, deep-sky object or meteor radiant card puts the white selection ring round the object
       (26, 24, 32 px), as a satellite's card does, while it is above the horizon.
UI-46a Constellation card picture: the figure from sky_cfig.h (gen_cfig.py from the same
       d3-celestial lines as the map; gnomonic about the figure's centre, north up, east
       left, fitted to 34 of 40 px), drawn into the card's 40 px canvas (shared with the
       Moon picture, which is redrawn when it comes back): lines #7F96D7, stars white,
       1/3/4 px by magnitude (fainter than 3.2 / 1.5-3.2 / brighter than 1.5).
UI-38  Aurora notice: when tonight's dark window (Sun below -12°, starting within 12 h)
       has the most Kp giving "low in north" or "overhead", the status line (only when
       it would be all-is-well or empty; warnings and errors keep it) shows the MDI
       aurora icon and "Aurora possible|likely after|until <time> - <word>" in 0x7EE0B0
       (mono14, 1 px higher than the status line; the status line's font otherwise),
       word by Kp: <3.5 faint, <4.5 moderate, <6 strong, else very strong. While dark,
       a glow hugs the northern horizon (true north, follows the map heading): 18 arc
       bands fading inward and to the sides, reach 32/48 px, peak opacity 48/64
       (possible/likely). Re-evaluated every 10 min and on each new Kp download. The
       Sun card's aurora line uses the same words ("Aurora strong, Kp 5: overhead likely").
UI-29  Units: heights, ranges and speeds in km or miles (switch "Distances in
       Miles", default on since 4.3.0), on the card and the list; applied immediately.
UI-30  Object-type icons (MDI): space-station (ISS), trash-can (R/B, DEB),
       satellite-uplink (Starlink), crosshairs-gps (GNSS: G/E/R/C tag), earth (GEO),
       satellite-variant (anything else); the list also has weather-sunny (Sun) and
       moon-waning-crescent (Moon). Details card: 20 px, top right, in the title
       colour. List: a first 24 px column, 14 px icons in the row colour (the
       table's draw callback swaps the font for column 0); NAME narrows to 128 px.

## 5. Motion (MOTION)
MOTION-1 The ISS and visual satellites are propagated with full SGP4 (Vallado,
         trimmed from python-sgp4 2.27, MIT; deep-space terms included). Checked
         against skyfield: ≤0.02°.
MOTION-2 Starlink uses a light model: SGP4's secular rates (mean motion, node and
         perigee drift) from sgp4init on a Kepler orbit. Error ≤0.6° vs skyfield,
         cheap enough for thousands of objects.
MOTION-3 Positions are recomputed every 5 s (ISS), 10 s (satellites) and 30 s
         (Starlink) on the network task. Each fix holds two positions 10 s apart;
         between fixes markers are dead-reckoned along that arc (≤0.07° error).
MOTION-4 A marker MUST stay bound to one satellite id for as long as that
         satellite is above the horizon. Marker assignment MUST NOT depend on
         list order.
MOTION-5 Propagation continues offline; only element downloads need the network.
MOTION-6 Az/el MUST be computed on-device (TEME → ECEF via GMST → ENU, WGS84
         observer) for every object; the ISS and ordinary satellites share one path.
MOTION-7 Markers move once per 2 s tick; tweening is a non-goal (PERF-1).
MOTION-8 Next ISS passes are searched on-device: 4 days ahead at 60 s steps, rise
         and set by bisection, peak by golden-section search; passes peaking
         below 10° are skipped. A pass is "visible" when the ISS is sunlit and the
         Sun is below -6°.

## 6. Performance and stability (PERF)
PERF-1 The RGB panel is scanned continuously out of PSRAM. Any change that adds
       sustained PSRAM traffic or long main-loop work risks the panel losing sync
       (picture shifts), or LVGL failing to paint (blank, backlit screen).
PERF-2 CONFIG_LCD_RGB_RESTART_IN_VSYNC MUST be enabled (it re-syncs DMA every vblank).
PERF-12 Wi-Fi and lwIP buffers MUST come from PSRAM (CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP):
       in internal RAM they leave ~20 KB free and HTTPS downloads fail. The TCP window
       (NET-11) is 16 KB, so a download's bursts on the PSRAM bus the panel refills from
       stay small.
BUILD-7 C++ is compiled with -mtext-section-literals (local external component
       sky-tracker/components/sky_build: esphome build_flags passes only -D/-W flags): with
       every header inlined into main.cpp, a function's literal pool ended up more than
       256 KB from its code ("dangerous relocation: l32r: literal target out of range").
       New features go in their own translation unit (sky_extra.cpp, headers with SKY_IMPL).
PERF-3 CONFIG_LCD_RGB_ISR_IRAM_SAFE MUST NOT be enabled on this build: IRAM is
       already ~100% used, and the firmware rolls back at boot. PERF-10 now covers
       shifting during uploads instead.
PERF-4 buffer_size is 12.5% (57.6 KB), which ESPHome places in internal RAM (it
       tries internal first at 25% or less and falls back to PSRAM). LVGL then
       blends in SRAM and only finished pixels cross to the PSRAM framebuffer,
       leaving the PSRAM bus to the panel's bounce-buffer refills. Measured after
       the change: draw buffer internal, 127 KB internal free (largest block 57 KB).
       (50% was used before, when the black screen was wrongly blamed on buffer
       placement; HW-7 was the real cause.) A one-off "diag" log line 20 s after
       boot reports LVGL state, the buffer's location and free heap.
PERF-5 Marker positions and hidden flags MUST only be pushed to LVGL when they
       actually changed (rounded pixel position, visibility).
PERF-6 Map marker label text and marker colours MUST be rewritten only on fresh data
       for their layer, never on the motion tick.
PERF-6a HUD text (clock, countdowns, footer) MAY be set on the tick, but only
       when the formatted string differs from what is shown.
PERF-8 LV_INV_BUF_SIZE MUST be 128 (a build flag in the YAML). LVGL's default of 32
       dirty areas overflows once ~16 markers move in a tick, and LVGL then redraws
       the WHOLE screen through PSRAM, which made the panel jump every 2 s. With 128,
       a tick flushes ~15-22k px instead of up to 230k (host benchmark).
PERF-9 Nothing on the sky map may use opacity below COVER or shadows. Blending reads
       the PSRAM buffer back for every pixel. Pre-mix colours over SKY_BG instead
       (mix() in sat_tracker.h); the Sun's glow is an opaque halo disc.
PERF-10 CONFIG_SPIRAM_XIP_FROM_PSRAM and CONFIG_ESP32S3_DATA_CACHE_LINE_64B MUST be
       enabled. Flash and PSRAM share the MSPI bus: flash instruction fetches starved
       the bounce-buffer refills (jitter), and flash writes stalled the cache (shift
       during uploads). This is Espressif's recommended setup for a PSRAM framebuffer
       with bounce buffers, and it makes CONFIG_LCD_RGB_ISR_IRAM_SAFE (PERF-3) unnecessary.
PERF-13 CONFIG_ESP32S3_INSTRUCTION_CACHE_32KB MUST be enabled. Code runs from PSRAM
       (PERF-10), which the panel scanout keeps busy, so an instruction-cache miss costs
       ~1 us; with 16 KB LVGL calls took milliseconds each. Costs 16 KB of internal RAM.
PERF-15 The look-aheads run in an "astro" task on core 0 at priority 1, not in the map's 2 s
       tick: the alignment scan (UI-41, one day of 48 samples, ~120 ms, per step), the eclipse
       scan (UI-51, ~85 ms a syzygy) and the Milky Way (UI-64, ~150 ms; ~300 ms when the view
       changed, asked for by the star map and built into a second buffer). One step at a time,
       a tick's wait between (idle task, task watchdog). Results are handed over through
       atomic flags and taken by astro_collect at the start of a tick (the UI's copies are
       only touched there). Sunrise/sunset searches compute the Sun alone (astro::sun_el), not
       the Moon's series too. Measured: the map's tick ~1.2 s after the boot launch and ~300 ms
       every 2 s for 2 minutes an hour (alignments) and a few minutes a day (eclipses), 370 ms
       every 2 minutes (Milky Way); now (see the 4.6.27 change line).
PERF-15a The astro task never holds the PSRAM bus long (the panel lost sync after ~11 h on
       4.6.29, with the astro task and picture streaming the new load): alignments 6 half hours
       a step (~15 ms) then a 15 ms rest; an eclipse step (~85 ms) then 90 ms; the Milky Way an
       8 ms rest every 16 rows. A streaming picture (UI-59f) redraws only the band of rows new
       since the last redraw, 4 times a second (was the whole 360 px picture 5 times); the
       jpgdec task rests a tick per row of blocks.
PERF-17 The Last Animation FPS diagnostic sensor (web UI System group, Home Assistant) is the frame
        rate of the last launch, undocking or splashdown animation, from the same count as the
        log line; unknown until one has played.
PERF-19 Screen-drawing numbers: LVGL's REFR, RENDER and FLUSH events are timed (refresh count, mean and longest
        refresh, strips, time drawing and flushing, kilopixels, and the time in each custom draw callback: the sky
        disc, the figure layer, the Milky Way, the aurora, the list rows), logged once a minute and on the debug
        command "perf"; a refresh over 150 ms is logged as it happens. The minute line also says whether LVGL's draw
        buffer is in internal RAM or PSRAM, and how much internal RAM is free.
PERF-20 Debug commands over the network, without a finger: the API action debug_cmd (tools/dbg.py calls it and reads
        the log stream) takes "perf", "mem", "anim <launch|dock|undock|splash|octopus>", "reset", "state", "close" (the viewers, a card, the finder, and it returns to the sky page), "open <sun|moon|earth|region|uaf|planet N>" and "page
        <sky|list|settings|about|debug>"; a command counts as a touch (the one-minute idle close would shut what it
        opened). No serial port is needed: opening it resets the board, and a reset within a minute of a flash rolls the
        update back (safe mode's "boot is good" mark comes after a minute). tools/dbg_screens.txt opens every screen.
PERF-20b The JPEG buffer and the box filter's sums (1.5 MB together) are allocated when a picture job needs them and freed when the net task's
        queue is empty. They were kept for good against fragmentation (4.6.22), which left ~160 KB free on a unit and no
        room for the octopus's two 450 KB pictures.
PERF-21 The aurora glow (UI-38) is one ARGB picture (184 x 72, half size, north up, worked out once per likelihood and
        radius), drawn rotated to the map's heading and doubled, not ~250 translucent arcs: the arcs cost ~350 ms per
        strip and ~1.1 s for a redraw of the disc, which happened every ~10 s while it showed, so touches were lost.
        The arcs stay as the fallback if the 53 KB picture cannot be had. A custom draw callback MUST NOT do dozens of
        translucent draws per call.
PERF-22 While a full-screen overlay is open on the top layer (the picture viewer, the Find pointer, the compass
        calibration), the page under it (the active screen's top-level objects) is hidden: LVGL draws the top layer over
        the page, so each redraw of a picture still downloading, of the finder's arrow or of the calibration ring (both
        at 5 Hz) first redrew the whole sky map (~1.1 s a refresh; the calibration ring lagged the turning). Shown again,
        and redrawn, when the last overlay closes (page_hide_under / page_restore_under, a hold count; the finder closes
        under the viewer). (Hiding the screen object itself is not safe in LVGL.) Viewer refreshes: ~9 ms mean. The page's
        own show/hide of an object meanwhile (the alert icon's
        glyph/picture rotation, the card, the scrub panel) goes through page_show(), which edits the viewer's list
        instead of the object while the viewer is open: close shows what the page wants shown then, not at open.
PERF-23 The logger is at INFO (230400 baud on UART0, the USB socket's chip). At DEBUG the boot printed ~600 lines (the display's
        init commands and ESPHome's configuration dump); each is a blocking write, ~1.5 s in which the main loop could not draw the
        loading screen. Now ~45 lines. A tag cannot be more verbose than the global level, so the request log line (NET-13) is INFO.
PERF-16 The display MUST NOT stay shifted: in IDF 5.5.5's RGB driver with bounce buffers and
       CONFIG_LCD_RGB_RESTART_IN_VSYNC, the DMA restarts from bounce buffer 0 every frame but
       bb_eof_count (its parity picks the buffer each refill goes to) is never reset; one late
       interrupt leaves it odd, and every refill then lands in the buffer being sent: the
       picture shifts down 10 rows (one bounce buffer) with noise until a reboot (seen after
       ~11 h; forced on the device with heap walks: 20 odd frames in 4 bursts). The vsync hook
       (vs::on_vsync, same interrupt, just before the restart) sets the count to 0 and, when the
       copy position isn't its healthy 2 bounce buffers (measured at every vsync), to 0, which
       the restart refills from. The private fields are found next to the hook's own pointer in
       the panel struct and checked (frame size, bounce size, expected EOF count) before use;
       unrecognised, the fix stays off and says so. "Display Resyncs" (diagnostic) counts the
       frames put right; each is logged.
PERF-16b Each resync's log line carries its context: reason bits (count odd / copy position off), the vsync gap that ended in it and
        the frame period, the last flash write (partition erase/write: ms before, bytes, duration, count; "IN PROGRESS" if one
        is running), the HTTP job (running/idle, its name, ms since it ended), the JPEG decoder, the animation, free PSRAM and
        internal RAM. A heap walk (heap_caps_get_largest_free_block on PSRAM) causes a resync: it must not run periodically (only the
        "mem" debug command). UI-15b: the map's N E S W letters use C_TEXT.
PERF-14 Status-line changes are drawn behind the scan: the panel's vsync interrupt (an
       esp_lcd RGB panel callback; ESPHome's mipi_rgb registers none) times each frame, and
       when the status text changes draw_hud waits (at most one frame) until the scan and its
       bounce-buffer refill are past the line, then calls lv_refr_now(). With one PSRAM
       framebuffer, a write across the rows being scanned out shows as a one-frame tear.
PERF-11 When a restyle binds more than 8 new markers (a layer switched on), the whole
       sky is invalidated first. Otherwise each marker adds its own small dirty
       area and LVGL redraws the stars and constellation lines under every one of
       them (MEO on: a 1.9 s LVGL stall); inside one full-sky area they fold into
       one redraw.
PERF-7 With fetching off the loop, "took a long time" warnings SHOULD be under
       ~100 ms. Anything in the seconds means work has leaked back onto the loop.

## 6a. Network (NET)
NET-1  ESPHome's web server runs on port 80 (version 3, with the UI bundled locally so
       it works without internet, e.g. on the fallback AP). Firmware upload from the
       web page is ON, as asked. The web UI has no login, so anyone on the LAN can
       change entities or flash firmware; add `auth:` to the web_server block if
       that matters. The Builder's encrypted native OTA (BUILD-1) still works.
       The page's logo links to this project's GitHub page, not esphome.io/web-api (ESPHome
       hardcodes it in its bundled page): tracker-common's tracker::web swaps the link in the
       page it serves at "/" (NET-10; it replaces the build-time patch in __init__.py). A
       later ESPHome that words the page differently leaves the link alone and warns.
NET-1b The 22 entities of the web page's Sky, Satellites and ISS sections (aurora and solar wind, Next Launch,
       the satellite counts and layer switches, LEO cone, the ISS pass) are `internal: true`: shown on the web page
       (`include_internal`) but not in the API, so Home Assistant gets no state for them. The other sections are unchanged.
NET-2  Fallback AP "Sky Tracker - XXXX", where XXXX is the last 4 hex digits of the
       MAC, with no password. The captive portal serves Wi-Fi setup while the AP is
       up. The name is set at boot (on_boot priority 1100, before Wi-Fi), because
       ESPHome's ap ssid must be a literal. ESPHome's captive portal can take a
       firmware upload while the AP is up, so an open AP allows that during a Wi-Fi
       outage. This was accepted as asked.
NET-2a If Wi-Fi does not connect, the fallback AP starts after 30 s (ap_timeout;
       ESPHome default 90 s). Nothing reboots the device away from it: wifi
       reboot_timeout 0 s, and api reboot_timeout 0 s (the default 15 min "no HA
       client" reboot would drop anyone in the middle of configuring).
NET-2b Wi-Fi status page (the boot page): a centred column (380 px wide) of the logo
       (UI-65, 200 px), "Sky Tracker" (Roboto Light 34, white), a status line (Roboto 22,
       white), a body line (Roboto 22, 0xB0B0B0) and the add-on sensor lines (mono16), on
       black; the firmware version lower right (4.5.38: the logo and name replace the MDI
       wifi icon).
       - It is the first LVGL page, so it is what the device boots into; the map is
         not shown until Wi-Fi connects. Page flips skip it.
       - Connecting: "Connecting to Wi-Fi", and the saved network name (substitution
         wifi_name from the wifi_ssid secret).
       - Fallback AP up: "Set up Wi-Fi", "Join 'Sky Tracker - XXXX'\nfrom your phone".
       - Checked every 2 s. On connect it fades to the map. After 10 s without
         Wi-Fi it comes back, but never over the settings page.
NET-7  Time: SNTP (pool.ntp.org) plus Home Assistant time as a second source.
       SNTP starts at boot, before Wi-Fi, so its first requests fail and lwIP backs
       off (15 s doubling to 150 s); after a slow Wi-Fi join the clock could stay
       unset for minutes. wifi on_connect calls sat::sntp_kick()
       (esp_sntp_restart) to ask again at once, and HA sets the clock as soon as it
       connects.
NET-8  No network calls until Wi-Fi is up, and none while it is down.
       - Fetches: the loop writes net::link_up from network_up() every tick; while
         it is false nothing is scheduled, and the fetch task drops any job still in
         its queue. On reconnect every layer refreshes at once (Starlink keeps its
         45 s offset).
       - SNTP: stopped at boot (on_boot priority 215, straight after its own setup at 220;
         it used to be stopped only at -100, after the slow start-up, so it had already asked
         before Wi-Fi) until the first Wi-Fi connect and again on
         every disconnect; wifi on_connect starts it or asks again (NET-7).
NET-3  (Removed in rev 4: no API key is needed. CelesTrak is fetched over HTTPS
       with the ESP-IDF certificate bundle.)
NET-5  api max_connections is 8 (ESPHome default 5). HA holds one, and every open
       log viewer (Builder, CLI) holds another. When the limit is hit, a new client is
       dropped right after the Noise hello, which the client misreports as
       "Try enabling encryption on the device" (EncryptionHelloAPIError). The
       encryption key is not the problem.
NET-6  The web page groups entities into sections (web_server v3 sorting_groups;
       Home Assistant is unaffected), in this order: Location (Latitude, Longitude,
       Magnetic Declination, GPS Satellites and Altitude, Time Zone, Map Heading, Compass Offset and Reverse, Calibrate Compass, Heading Source, Location Source),
       Sky (Aurora Kp, solar wind, Next Launch, aurora chance),
       Satellites (LEO Cone, Show LEO/Starlink/MEO/GEO/Orbital Debris and the
       counts), Celestial (Show Stars & Constellations, Stars Only After Dusk, Show
       Motion Trails, Show Planets), Alerts (NET-6a), Display (Backlight, Auto Brightness, 24-hour
       Clock, Distances in Miles, Night Mode), ISS (Elevation,
       Azimuth, Overhead, Next Pass), System (Reboot and the NET-9 diagnostics).
       ESPHome's OTA upload form always comes last.
NET-6a The Alerts section holds the alert switches in the settings Alerts tab's order (UI-41j):
       Aurora, Planet, Sky Event, Lunar, Solar, Launch, Event (dockings), Splashdown, Station,
       Comet Alerts (they were under Celestial), then Space Weather, Re-entry, On This Day and
       Launch Countdown.
HW-9d Calibration needs a real ring: the circle fit's radius is at least 60 counts, a sample fills a sector only within 40% of that radius
      from the fitted circle, and calibrate_finish() rejects X/Y ranges under 120 counts (a unit that did not move saw ~30).
HW-9b  Guided compass calibration (sky_sensors.h): each fresh sample during a run is
       measured about a circle fitted to the samples so far (algebraic least squares,
       about the first sample), giving the 10° sectors seen, the total turn and the
       turning rate (smoothed). Done at 35 sectors and 40 samples, or 60 s (4.6.44: a net
       full turn is no longer required: turning back and forth filled the ring while the
       net turn stayed under 360°, and the run waited out the 60 s; the page under the screen is
       hidden, PERF-22, and the percentage label has a fixed width so it stays centred in the ring);
       the result (min/max centre and scale, as before) is saved at once. Screen on the
       LVGL top layer; pace: over 50°/s "Slow down", under 8°/s "Turn a little faster".
       The Location-tab button is disabled while no compass is detected.
DATA-13 SatNOGS fallback: while CelesTrak refuses (a failed pass or its 2 h hold), the ISS
       and Tiangong elements come from db.satnogs.org (TLE from Space-Track; tle_to_omm, at
       most hourly); the status line adds "ISS via SatNOGS" and passes are recomputed. When SatNOGS has
       filled in, a failed ISS or Tiangong download is not shown (no warning, no icon, UI-41o) and is only logged;
       a failed satellite list still is (4.6.57).
NET-9  Diagnostic entities (entity_category diagnostic; web group System):
       Uptime, Wi-Fi Signal, IP Address, Wi-Fi Network, Firmware Version
       (a template: "ESPHome <version> · Sky Tracker <fw_version>", no hash or
       build timestamp),
       Free Internal RAM, Free PSRAM (heap_caps_get_free_size only, never a heap
       walk: FAIL-9), Orbital Data Age (h), Satellites Tracked, Starlink Tracked,
       Data Status (the UI-25 text). Every entity carries an MDI icon. GPS Satellites
       and GPS Altitude carry state_class measurement (HA long-term statistics).
NET-10 Browser-tab icon: a sun (disc and eight rays, C_SUN #FFD54A, inline SVG).
       The bundled v3 page has an empty icon and no option for one (js_include is
       not loaded by it), so tracker-common's tracker::web (with sky_web.h's icon and badge) answers GET "/" first: at boot (on_boot 600,
       before web_server's setup) ESPHome's own INDEX_GZ is inflated into PSRAM
       with the ROM miniz, the icon link is replaced, and the page is served
       uncompressed (~78 KB). The app's firstUpdated() sets the first
       link[rel~='icon'] to its house icon, so that selector is renamed in place to
       link[rel~='none'] (same length). An ESPHome update brings its new page along. Any
       failure leaves ESPHome's handler serving its page; while the captive portal
       is active it keeps "/".
NET-10a Header logo (top left, the esp-logo element, 52x40): a 40x40 badge, dark
       sky disc (#0B1220, rim #3B4C70) with a dotted cyan orbit (#18BCF2), a
       satellite on it, three stars and a small Sun (#FFD54A). Swapped into the
       same served page as NET-10 (the app's fixed SVG string); if it isn't found,
       ESPHome's logo stays.
NET-4  Entities carry icons: ISS Azimuth mdi:sun-compass, ISS Elevation
       mdi:angle-acute, ISS Overhead mdi:space-station (ESPHome sends one static icon;
       per-state icons are set in HA), Backlight mdi:brightness-percent, Next ISS Pass
       mdi:calendar-clock, Satellites/Starlink Overhead mdi:counter. A restart button
       "Reboot" (entity_category diagnostic) is exposed to HA and the web UI.NET-11 Download speed: CONFIG_LWIP_TCP_WND_DEFAULT 32768 and TCP_RECVMBOX_SIZE 32 (a
       download is limited to window / round trip), CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP (the
       buffers may live in PSRAM; internal RAM is ~70 KB free), HTTP buffer and reads 8 KB.
       A failed esp_http_client_open is retried once after 1 s. Every download of 50 KB or
       more logs "<what>: N KB in S s (R KB/s; D s of it decoding)".
NET-12 Connection reuse: one kept-alive esp_http_client, reused (esp_http_client_set_url)
       while requests go to the same host; closed on a request to another host, any error, a
       non-200 whose body can't be flushed, or a body left unread. A reused connection the
       server has closed is replaced at once; a fresh connect that fails is retried twice,
       a second apart (NET-11). The download log says "reused connection" or "connect".
NET-2c The Wi-Fi status page's second line is the SSID being tried (the station entry ESPHome
       selected: credentials saved in flash, or built in), refreshed while it shows; the
       substitution wifi_name only if none is known.
NET-13 Each request's URL goes to the log at DEBUG when it starts ("<what>: GET <url>"), and the
       failure lines (client init, connect failed, HTTP <code>, read failed) end with the URL,
       so any download can be tried by hand from a browser.
NET-16 The HTTP client's receive buffer is plain malloc, i.e. internal RAM (this build uses SPIRAM_USE_CAPS_ALLOC, so the
       sdkconfig malloc threshold does not move it to PSRAM). Its size follows the largest free internal block: 8 KB from
       20 KB, 4 KB from 10 KB, else 2 KB. An 8 KB buffer failed to allocate ("download was cut short") on a unit with
       ~12-25 KB free and a 7 KB largest block.
NET-16b The AES hardware takes an internal-RAM DMA buffer for each TLS record (the TLS buffers are in PSRAM). With ~22 KB internal
       free, a 7 KB largest block and lows of 9 KB it failed ("esp-aes: Failed to allocate memory"), cutting the Poker Flat
       download after 15887 bytes. Hardware crypto stays; internal RAM is freed instead: the sat_net stack 20 -> 12 KB and the astro
       stack 8 -> 5 KB (measured peaks 6 and 2 KB: the mem command prints each task's use). Nothing is moved to PSRAM that the panel's
       scan-out would compete with.
NET-16d The picture decoder task (jpgdec) took a 6 KB internal-RAM stack for every picture download, so internal RAM was at its
       lowest (8 KB free, 7 KB largest block) just when the TLS reads needed their AES buffers ("esp-aes: Failed to allocate memory",
       the Moon picture cut after 13679 bytes). Its stack is 3.5 KB (it uses 1.3 to 1.5 KB: the log prints it) and the sat_net stack
       10 KB (7 KB used). Measured over the Moon and Earth pictures: internal lowest free 13 KB (was 8), 19 KB free and an 11 KB largest block when idle; no download error.
NET-19 The Wi-Fi driver's hot paths are not kept in IRAM (CONFIG_ESP_WIFI_IRAM_OPT and CONFIG_ESP_WIFI_RX_IRAM_OPT off; both
       are on by default): 18 KB of IRAM (.wifi0iram 7.8, .wifislprxiram 6.6, .wifirxiram 3.6 KB in the map), which the
       heap gets back. Measured on the unit: internal RAM free 20 -> 33 KB at rest (lowest ever 17 -> 24 KB, largest block
       12 -> 23 KB), PSRAM total 64 KB less (the code now sits there). Cost: the Wi-Fi code runs from PSRAM like the rest, and
       the panel's resync counter ("frame start put right") read 4-5 in the first minutes of downloads against 2 before
       (none when idle). A download-speed comparison was inconclusive (the NOAA images are cached and the CDN varies); watch
       the "KB in N s" log lines. To undo: set both options back to y.
NET-17 TLS 1.3 is enabled (CONFIG_MBEDTLS_SSL_PROTO_TLS1_3, with SSL_KEEP_PEER_CERTIFICATE, which it needs). NASA's SVS (the Moon
       picture) answers a TLS 1.2 hello with a "protocol version" alert (mbedtls -0x7780, "could not reach NASA"). The other hosts
       still talk 1.2. Checked: the Moon picture loads, the main task's stack peak is unchanged (6.5 KB), internal RAM free was
       17 KB at the viewer open (was 23 to 26 KB).
NET-17b With TLS 1.3 on, the client hello offers RSA-PSS signatures (1.3 needs them for RSA certificates). A host that speaks only
       TLS 1.2 may pick one for its key exchange: allsky.gi.alaska.edu (Poker Flat, UI-75) signs with 0x0806 (rsa_pss_rsae_sha512),
       which mbedTLS's 1.2 client does not take ("Server used unsupported value in SigAlg extension 0x0806", -0x6600). In
       http_stream the try after a failed new connection is TLS 1.2 only (tls_version, no PSS offered); a host that connected that
       way stays TLS 1.2 only (one host remembered) until a connection to it fails, so the 10 s camera poll does not pay a failed
       handshake each time. Hosts that need 1.3 (NASA SVS) are tried with 1.3 first and again on the third try.
NET-16c The Earth and region downloads need ~1.5 MB of PSRAM at once (JPEG buffer + the box filter's sums). PSRAM free had shrunk to
       ~1.2 MB ("picture 2: out of memory"), 360 KB of it the Planets tab's picture buffers kept after the viewer closed. They are
       freed when the viewer closes (unless a picture job is running); the JPEG buffer is 768 KB, else 640 or 512 KB (the Earth
       picture is ~450 KB) when the 768 KB block is not there.
UI-80c Launch and event QR codes: the link is the best-ranked https video link, else the best info page; none, no QR.
       A launch's links come from its own reply (/launches/<id>/, 48 KB): the list has none. At most two such calls per list
       refresh, only when no launch is inside 120 min of its time, a link kept per id for 6 h (and in the flash cache).
UI-80d QR codes are scannable through glare: the event and launch cards show a "QR code" button (a code small enough for the card, 3 px a module, cannot be scanned on this screen); it opens the code on a white screen, 424 px (about 11 px a module, with a wide white margin), "Tap to close"; it closes on a tap or after a minute. (The launch countdown's own code is unchanged.)
NET-15 DNS check (dns_check, sat_tracker.h): on Wi-Fi connect and once a minute the DNS servers the unit holds are read; a
       change is logged ("dns (connected): main x, backup y, gateway z"); a unit with no main DNS server (a DHCP reply without
       one) gets the gateway as its main one, and every unit gets Cloudflare 1.1.1.1 as a backup when it has none, which
       lwIP tries when the main one does not answer. Why: on one unit every lookup of celestrak.org and
       services.swpc.noaa.gov failed ("getaddrinfo() returns 202", status line "Can't reach CelesTrak") for as long as it
       ran, while the router resolved the same names for another machine.
NET-14 The firmware check's and install's TLS connection MUST NOT start while the data task holds a
       connection or has a request in flight: about 20 kB of internal RAM is free, too little for two
       TLS sessions (the check failed with "sock < 0" or "esp-aes: Failed to allocate memory", seen
       in the web log, 4.6.36). sat::upd asks the data task to stay off the network (net_hold: 25 s
       for a check, 40 s for an install); the task drops its kept connection as it wakes (a JOB_DROP
       wakes an idle one), and the request starts once net_quiet() (no job running, no kept
       connection) or after 6 s. An install stops a download in progress: http_stream's read loop
       ends when its hold (or BUILD-6's pause) is on, and the job fails as a read error (its own
       backoff). A CHECK (hourly or tapped) does not: its hold only keeps new requests off the
       network (net_hold(ms, cut=false)), the request in flight finishes, and the check starts
       once net_quiet(), or after 3 min. One request waits at a time: a second while one waits only replaces it when its
       hold is longer (an install over a check); a check dropped that way is repeated hourly.
NET-13a Firmware update checks go through sat::upd (boot +3 min, hourly interval, Settings, the
       Upgrade Check button; the entity's own polling is off) and log "firmware: GET <manifest>"
       at DEBUG; each new answer logs "firmware: manifest has X, installed Y (newer, offered |
       nothing newer)" at INFO. The install's downloads are logged by ESPHome ("Connecting to").

## 7. Build and deployment (BUILD)
BUILD-1 OTA MUST use `encryption:` (reusing the API key), not a password.
BUILD-2 Installs go over Wi-Fi from the ESPHome Builder. The first flash after
        switching OTA auth must be over USB.
BUILD-3 Every change MUST pass `esphome config` before it is installed.
BUILD-4 A failed boot rolls back automatically, so a bad build costs one reboot.
BUILD-5 Changing sdkconfig options forces a full rebuild (several minutes).
BUILD-6 During an OTA upload, the loop stops queueing jobs and moving markers, and
        the task drops queued jobs. Both resume if the upload fails.

## 8. Known failure modes (FAIL)
FAIL-1 Solid black but backlit screen, with the diag line showing LVGL healthy ←
       the panel missed its init after a warm reboot (HW-7). A power cycle recovers
       it. Check that the priority-1100 on_boot reset is still in the YAML.
FAIL-2 Markers leaping across the map ← the marker-to-satellite binding changed;
       see MOTION-4.
FAIL-3 Picture shifted and staying shifted ← panel DMA desync; see PERF-2/PERF-3.
FAIL-4 "Secret not defined" ← the key was put in HA's secrets.yaml instead of the
       ESPHome folder's.
FAIL-5 Missing name tags ← more satellites than the pool (UI-14). The log says so.
FAIL-6 "'X' is not a member of 'sat'" after editing sat_tracker.h ← a region
       splice removed a neighbouring function. Compile the header on a host first.
FAIL-8 Panel jumps or tears when markers update ← too many dirty areas made LVGL
       redraw the full screen; see PERF-8/PERF-9. Check the build flag survived.
FAIL-7 Duplicate globals across sat_tracker.h and sat_net.h ← schedule and
       countdown targets live in sat_tracker.h only; sat_net.h keeps just
       clock_now() and the shared records.

FAIL-9 Anything that walks a heap (heap_caps_get_largest_free_block,
       heap_caps_get_info, heap_caps_check_integrity) holds the heap lock with
       interrupts off for milliseconds on the 6 MB PSRAM heap. The RGB panel's
       bounce-buffer ISR misses its deadline and the picture glitches or shifts.
       MUST NOT be called at runtime; heap_caps_get_free_size() is a counter read and
       is fine.
FAIL-10a The crash record carries the firmware version and, once the clock is set after the
       crash's reboot, the boot time (within seconds of the crash): Last Crash reads
       "4.6.30, Oct 8 07:58: Abort / ... / BT ...". Records in the earlier layout are dropped.
FAIL-11 Any loop that runs during setup for more than a moment (marker pools, the launch
       animation's rocket and capsule pictures) MUST call ui_feed_wdt() as it goes. Setup runs
       in the loop task; past the task watchdog's limit the device resets before the display
       comes up, every boot.
FAIL-12 PSRAM is never asked for a large block after start-up. The four element lists are
       reserved at their caps when the data task starts (satellites 400, GNSS 200, GEO 740,
       Starlink 13,000: ~2.6 MB, while PSRAM is in one piece), the flash cache is read
       straight into them, and a download clears and refills its list in place (the data
       task alone owns them); a failed download reloads the list from the cache. Rows past a
       list's capacity are dropped, never reallocated. The per-job position lists (2 s and
       30 s jobs) are persistent at full size, so their swaps with pending and the UI's live
       copies stop allocating. room_for() guards any growth: only with a free block that size
       plus 32 KB, else skipped. PsramAlloc aborts on failure: in 4.6.21 rebuilding the GEO
       list (and the Starlink scan's list) aborted once downloads had cut PSRAM into pieces
       of 60-240 KB with 2.5 MB free. Checked with TEST-1: 79 layer switches over 8 rounds
       of every list downloading each minute, no abort (4.6.21: abort within 9-69).
FAIL-13 The list's temporary rows are never built with plain `new`. ESPHome builds with
       CONFIG_SPIRAM_USE_CAPS_ALLOC, so `new` reaches only internal RAM (~22 kB free), and
       4.6.34's scrolling list (every object a row, up to 400 rows of 168 bytes) made
       draw_list's std::vector<Cells> grow past it: bad_alloc, which aborts (Last Crash on 4.6.35,
       Oct 9 4:38: Abort, decoded to draw_list's push_back at sat_tracker.h:2546). The rows, the
       per-layer row lists (800 each, past that a row is dropped) and the row maps are persistent
       PSRAM/reserved buffers, made on the first call and never grown (FAIL-12).
FAIL-12b The picture buffers (JPEG 768 KB, sums 777 KB) are taken first, before the orbital
       lists. The lists are reserved at what the cache holds plus a margin (satellites +48,
       GNSS +24, GEO +48, Starlink +800) and only for layers that are on, and grow by a quarter
       (one_more/push_room) only while PSRAM has the block; the per-job position lists grow to
       the most they have needed. 4.6.22-4.6.24 reserved every list at its cap (~3.4 MB with
       the job lists) ahead of the picture buffers: 0.2 MB was left and every picture failed.
FAIL-10 Crash capture (sky_diag.h): ESPHome's crash handler keeps the last panic in
       no-init RAM, logs it at boot and to the first API client, then clears it. At
       on_boot 600 (before the API) the record is replayed through a logger callback,
       saved to the skydata sector 0x0F3000 (magic, CRC, firmware version) and shown
       on the debug page (reset reason, then up to 8 lines) and as the "Last Crash"
       text sensor (reason / PC / backtrace PCs, decodable with the release's .elf from
       the build artifact) until the next crash replaces it. Until 4.6.22 it used
       0x0F1000, the launch list's sector (UI-54a), which overwrote it: every record
       was lost at the next launch-list save.

## 9. Verification (VER)
VER-3  Design comps are made in docs/comps (PNG/GIF, not checked in), rendered by tools/host_test/make_comps.sh:
       the settings tabs by render_settings.py (the page's LVGL calls lifted from ESPHome's
       generated main.cpp, LVGL built with ESPHome's lv_conf.h, fonts rebuilt from the YAML),
       the boot launch (BOOT_GIF=1) and the test suite's screens (docs/renders), drawn on
       the cached CelesTrak lists (RENDER_REAL=1; fake data where CelesTrak refuses). The checks
       run separately on the test data.
       Pictures are the real ones (tools/host_test/fetch_images.py: GOES SUVI, Dial-A-Moon
       at the test's hour, GOES GeoColor, Wikimedia planet photos, JPL comets), cached and
       not committed; without the cache gen_fixtures.py draws stand-ins.
TEST-1 Download stress: tools/host_test/fetch_celestrak.py caches the CelesTrak files (at most
       one fetch per file per 2 h); tools/host_test/celestrak_server.py serves them on the
       firmware's paths. A debug build sets net::celestrak_base to that server (no CelesTrak
       403 hold is loaded then), net::ELEM_REFRESH_S = 60 and ELEM_PERIOD = 30, so every
       list downloads each minute while layers are switched. Release builds keep
       celestrak.org, 12 h and 300 s.
VER-1  Orbital and astronomical maths MUST be checked against an independent
       implementation (e.g. pyephem) or a simulated orbit before installing.
VER-2  Drawing code SHOULD be compiled and exercised against real LVGL on a host;
       sat_net.h SHOULD be syntax-checked against stubbed ESPHome/IDF headers.
       A full `esphome compile` with the matching ESPHome version satisfies both.
VER-3  After every install, the device log MUST show a successful boot, a
       satellite count, and no rollback message.
VER-4  Display faults MUST be confirmed by eye on the panel; logs cannot see them.

## 10. Non-goals
NG-1   (Dropped in rev 4: orbits are now propagated on the device.)
NG-2   No historical logging or charting on the device.
NG-3   Touch input is limited to page switching, tap-for-details (UI-24) and the
       settings page.
NG-4   No animation between motion ticks (MOTION-7).
