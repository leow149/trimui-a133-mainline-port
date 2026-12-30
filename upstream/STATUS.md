# Mailing list check, 2026-12-26 (repeat right before sending)
DO NOT SEND (others were first):
- 13-codec: Alexander Sverdlin, "Add Allwinner A100/A133 audio codec support", 2026-12-19
- 02-phy-sun4i-usb patch 1: Bobek Brzeczyszczykiewicz, v5 3/3, 2026-12-25
- 03-musb-sunxi patch 1: Rajan Yadav, v4, 2026-12-18
- 08-cedrus patch 1: Arun Iyengar, "bound the wait for the bit skip", 2026-12-01
ADAPT FIRST: 16-cpufreq (Rajan Yadav, A133 speed grades v2, lacks our A133P data), 11-uart (James Hilliard, 8250_dw v15),
10-pwm (James Hilliard, H616 PWM v12), 02 rest (Vinicius Pedrosa, phy0 detect work v2), 05-display, 06-gpu
SENT 2026-12-26: 01-mmc-pwrseq, https://lore.kernel.org/r/20261226014629.440806-1-leow149@lucidmail.xyz
NEXT: basic board DT (send-02, branch send/02): READY for review + sign-off by the user, send after 7.5-rc1. Tested 2026-12-26 incl. reboot (with BL31 memory reserved in U-Boot). Before sending: rebase onto rc1, repeat schema + duplicate checks, make.sh, send.sh --dry-run. Untested: pressing the volume keys and the slider.
READY 2026-12-26, waiting for the user: send-03 (AXP717 charge current fix, to sign) and reply-rajan (A133P c0 table for Rajan's CPU series, no signature needed). Next candidate: AXP717 battery current scale (iio, ed0cca5c2), a few days later.
SENT 2026-12-26: send-03 https://lore.kernel.org/r/20261226021841.451303-1-leow149@lucidmail.xyz ; reply to Rajan 20261226021815.451136-1-leow149@lucidmail.xyz
WITHDRAW 01-mmc-pwrseq: already fixed by 586a87701101 (reset core, in v7.4). Reply prepared in withdraw-01/. Drop it from a133-next and a133-7.4.
RULE: before each send, check that the bug still happens on unpatched linux-next, not only the lists for duplicates.
2026-12-26: 01-mmc-pwrseq WITHDRAWN by the user (on the lists). Dropped from a133-next (85 commits, backup/a133-next-before-drop01); a133-7.4 still has it, drop at the next kernel update.
Rechecked on unpatched next, bug still in the code: AXP717 current scale, phy0 host mode, fbcon cursor, DSI long reads, imagination sleep PM + close order.
NEXT small fix: AXP717 current scale (iio). First update the comments that call the scale/offset "unknown" (axp20x_adc.c ~288, axp20x_battery.c axp717 CURRENT_NOW, "~450 mA offset") and recheck near-zero readings. Not before ~2026-12-29.
READY FOR USER REVIEW (unsigned, after 7.5-rc1): send-06-ibat, branch v1/axp717-ibat, iio AXP717 battery current 0.5 mA/count, new description. Data: tests/battery/axp717-sweep-20261226.csv + fnb-20261226.csv (tools axp717-meter-sweep.py, axp717-meter-fit.py). Raw rises 1.97 counts per mA of ICC (256..1024 mA); raw/2 agrees with the meter at 90 % efficiency within ~6 %. When not charging the register shows a floor: 126 raw (ICC < 256 mA) or 505-530 (ICC >= 256), also while discharging (that was the "245 mA" of the standby log). NEEDS linux-7.4 message update too (7a739195c, same code). Old text ed0cca5c2 is obsolete.
BOOST error message ("Cannot disable BOOST" without boost OPPs): already fixed in next-20261221 (ret = 0), nothing to send.
READY FOR USER REVIEW (2026-12-26, unsigned, send after 7.5-rc1): send-04-regulator, branch v1/fan53555, 2 patches to Mark Brown, Liam Girdwood, linux-kernel. 1/2 fan53555 NORMAL mode clears the mode bit in vol_reg instead of mode_reg (TCS452x: output off, RK860x: -400 mV); found by reading, known to sashiko since July 2026 (SYR82X modes thread), unfixed in broonie for-next on 2026-12-26, COMPILE TESTED ONLY (was not in the test kernel; our chip is registered as SYR828, same register). 2/2 regmap cache, tested on HW: I2C irqs 2500 -> 330/s in games, 29 -> 3 per freq change, 144 register checks incl. after 2x s2idle without mismatch, SM64 91-93 -> 93-96 % (3 runs), dropouts 181-199 -> 118-143 per min, MK64/NFS unchanged. Duplicate search: linux-rockchip, web, not complete for LKML. W=1 each + checkpatch clean.
send-05-charge-v2 (branch v2/axp717-ccc): HW tested (pause 0, raise to 128/1024/1920 mA works) and W=1 clean; waits for a maintainer reply to v1, add the v1->v2 changelog below ---.
Test kernel: build-artifacts/test-20261226, booted once, no new errors; handheld is back on the normal kernel.
2026-12-26 evening: no human replies on linux-pm/linux-mmc/linux-sunxi, only sashiko-bot. Its comment on the charge current fix is right: ccc_reg/ccc_mask already exist, no callback needed. v2 drafted: linux-next-series branch v2/axp717-ccc (1a0de3a0c, on next-20261221), compiled W=1, NOT tested on hardware. Wait for a maintainer before sending. Before sending: hardware test, add the test text and the AI disclosure, sign-off by the user, changelog v1->v2.
CHECK: U-Boot patch 0004 says a warm reset keeps the VDD-SYS voltage; the CLDO2 marker test showed an AXP717 register back at its default after a watchdog reset. Test with DCDC1 before submitting. The TF-A restart message is corrected (027edbc73).

2026-12-28 11-uart: UART_HALT was written at the wrong address (0x290, not 0xa4) in all earlier versions. Fixed and folded into the original patch in a133-upstream and a133-next (old state: refs/backup/halt-20261228/), series exported again. In a133-7.4 it is still a separate commit on top: squash it into a61e95e41 before running tools/plan.py again. The new version is only build tested on linux-next. Still to adapt to James Hilliard's 8250_dw series before sending.
SENT 2026-12-28: reply to Marc Taylor (offered to test 01-mmc-pwrseq on an RG35XX Plus): patch withdrawn, asked whether plain v7.4 probes Wi-Fi there. reply-marc/

2026-12-28 REVIEW FIXES are only in a133-7.4 so far. HOLD BACK 02 (HOST_SS no-op broke host-only phy0 boards; VBUS delay re-arm), 04 axp20x_usb_power BC1.2 (500 mA on unplug), 06 imagination sleep PM (drain jobs), 17 vcc-pf (vin supply + binding), 20 panel Kconfig (depends on DRM=y), 21 DTS (cd-gpios, vcc-pf vin), Wi-Fi: port to a133-upstream/a133-next and export again first.

2026-12-30 CHECK against next-20261229 + lists (lists/d30). v7.4 = 20 Dec, so 7.5-rc1 ~3 Jan 2027. Small standalone FIXES don't wait for rc1.
- Can go now, apply cleanly, no duplicate found: send-06-ibat; send-04 patch 1 alone (patch 2 = optimisation, after rc1); DSI long reads (91ea6ad3e); fbcon cursor (174bc6f46), both need clean send-NN texts; iommu sun50i PM ops (6ee862adb) + DM_AUT_CTRL overwrite fix (to write + test; ACI_RD write uses the same register 0xb4 as ACI_WR).
- musb extcon notifier (f9e5d6cc4): DUPLICATE of Rajan Yadav v3 3/3, 2026-12-15 (theirs covers sunxi_musb_exit, compare the probe error path) -> don't send.
- Bluetooth hci_le_conn_update_sync (2e8fa6837): applies, but Kyle Pepper's RFC v2 (2026-12-03) + Luiz' answer discuss the same wait -> read that thread first, refer to it.
- mixer PM (c982045e2, 3146ef819): don't apply to next, rework first.
- sun50i-iommu: Arun Iyengar's prefetch fault series (2026-11-10) touches the same driver.

LIST CHECK 2026-12-30, complete (22 local lore archives, lkml from May 2021, all 85 patches of a133-next plus 7 candidates; tool: ~/claude/kernel-lists/find.py, replies.py):
- 0033 (imagination, jobs still running at file close): SAME BUG as Ryan Brue, "drm/imagination: Let running jobs finish before unmapping on file close", 2026-12-18, also GE8300, waits by polling for 500 ms; no maintainer answer yet, the review bot raised 4 points. Don't send ours as a competing patch; offer test results / our fence approach as a reply (user's decision).
- 0032 (imagination sleep ops): Baihui Liang reworks runtime suspend and pvr_remove() (v4 2026-12-03, discussion still open 2026-12-28). Rebase on the outcome.
- IOMMU: Arun Iyengar dropped the prefetch series for now (2026-11-12, waits for the H616 display driver), so no conflict. No one else has sent PM ops for sun50i-iommu.
- fan53555 mode register: free. Victor Krawiec's Silergy mode patch (applied 2026-07-28) deliberately left the wrong register alone for vendors with a separate mode register, as untested. That is the bug ours fixes; refer to 99bc5744e966.
- AXP717 battery current, DSI long reads: no duplicate found.
- A100 display (Parthiban Nallathambi, 22 patches, 2024-12-27): never got a v2 on the list. Review wishes: compatibles with fallback, conditions per SoC in the bindings, dt list in Cc. Ours have the fallbacks; Cc Parthiban.
- AI-written text: generated-content.rst allows it when disclosed, but maintainers may refuse. Krzysztof Kozlowski (DT bindings) refuses AI-written commit messages, repeatedly in Nov 2026, also on Rajan's A133 series (2026-11-25). Concerns our 23 binding patches: the user should write these messages personally. Thomas Zimmermann asked for shorter text (2026-10-16). Keep all messages short.

SENT 2026-12-30 with send-07-fixes/send.sh (AXP717 battery current, fan53555 mode bit, DSI long reads; branches v1/axp717-ibat, v1/fan53555, v1/dsi-read; replaces send-04 patch 1 and send-06). Built with W=1, applies to next-20261229, dry run fine. AI note and test details below the --- line (Jonathan Cameron, 2026-12-12).
  https://lore.kernel.org/r/20261230010905.2072708-1-leow149@lucidmail.xyz (battery current)
  https://lore.kernel.org/r/20261230010955.2073064-1-leow149@lucidmail.xyz (regulator)
  https://lore.kernel.org/r/20261230011043.2073398-1-leow149@lucidmail.xyz (DSI)
  Ping not before 2027-01-13.
SENT 2026-12-30 (IOMMU 20261230015403.2105669-1-leow149@lucidmail.xyz, fbcon 20261230015453.2106011-1-leow149@lucidmail.xyz; ping not before 2027-01-13): send-08-fixes/send.sh (2 sun50i-iommu fixes as a series, branch v1/iommu-sleep; fbcon cursor, branch v1/fbcon-cursor). Tested as images/kernel-20261230-iommu on ROCKNIX.
2 GHz test 2026-12-30: no calculation errors; Conker 94.2 -> 97.0 % speed, Perfect Dark 89.5 -> 91.3 %, 6-7 C hotter, throttles in Conker. Not in the DT. Writing 0 to cpufreq/boost does not lower the limit in 7.4 (fix by Ananthu C V on the list, v7, 2026-12-28).
IOMMU write test 2026-12-30 (images/iommu-writetest-20261230 in the ROCKNIX dir): VE buffers mapped read-only, old 0xb4 value: all frames written, no fault; fixed value: 14 faults "master 2, dir wr", decoder times out; normal again afterwards.
DSI read, review bot 2026-12-30, 3 points, all valid: RX flag check may break A31/A64, dead multi-byte loops, no 0x3f mask. v2 = branch v2/dsi-read (no RX flag check, one byte only, mask), tested 2026-12-30 on the ER68576 (18/18 ID reads right, boot + 5 sleeps), note in send-07-fixes/note-dsi-v2. Send v2 after a few days; check for maintainer comments first.
SENT 2026-12-30: reply to the review bot on the fbcon patch, 20261230020817.2113068-1-leow149@lucidmail.xyz (reply-fbcon/). Race with fbcon_del_cursor_work() is real but harmless; offered a v2 with READ_ONCE()/WRITE_ONCE() and a cursor_blink_on check. No human answers to any thread yet. Always send from send-03 (mail settings are only in the kernel tree).
IOMMU 2/2, review bot 2026-12-30 (sashiko-outbox-292248@kernel.org), 4 points, all valid but rare: cedrus has no system sleep ops and may still decode in suspend_late; IRQ handler and lazy TLB flush can touch the gated IOMMU; clock count underflow when enable fails in resume.
  Plan for v2: don't turn the IOMMU off in suspend, only write the registers again in resume_noirq, like ipmmu-vmsa. That avoids all four. Written and tested 2026-12-30: branch v2/iommu-sleep, note send-08-fixes/note-iommu-v2, images/kernel-20261230-iommu2 (8/8 sleeps, 3 of them while decoding; registers and frames identical).
SENT 2026-12-30: replies to the review bot, IOMMU 20261230021339.2115231-1-leow149@lucidmail.xyz, DSI 20261230021342.2115302-1-leow149@lucidmail.xyz (both announce a v2).
v2 of the IOMMU series and of the DSI patch: send from about 2027-01-07 (at least one week after v1, not in the merge window), check for comments first. cover text of the IOMMU series: note-iommu0 + note-iommu-v2.
Ryan Brue's close patch tested 2026-12-30 (images/gpu-close-20261230 in the ROCKNIX dir), 20 kills each of vkcube/vkmark/glmark2: no fix 0/34/183 context resets (every vkmark and glmark2 run), Ryan's patch 0/0/0, our 0010 0/0/0. SENT 2026-12-30: reply with Tested-by, 20261230023918.2133489-1-leow149@lucidmail.xyz (reply-ryan/). If his patch is merged, drop our 0010.
AXP717 battery current: Reviewed-by: Joshua Crofts <crofts@kernel.org>, 2026-12-30 (b4959b58-89a8-44e0-a984-3c9fac2a9448@kernel.org). Waits for Jonathan Cameron to apply it. Add the tag if a v2 or resend is needed.
