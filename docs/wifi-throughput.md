# XR829 Wi-Fi throughput (2026-11-07)

> **Current state (2026-12-25):** WPA3 is fixed and faster than WPA2 was. The sections below are the
> history; patch numbers and "open" points in them are from their date.

## WPA3 A-MPDU and driver throughput (2026-12-25)

TCP over WPA3 (SAE, MFP), 40 MHz AP, Mbit/s:

| | receive | send |
|---|---|---|
| Before | 21-23 | 24-25 |
| Patched firmware (A-MPDU) | 56 | 58 |
| + driver patches 0112, 0114, 0115 | 79-85 | 64-70 |

- **Root cause:** the firmware (52.73) handles ADDBA/DELBA itself, but looks for the action category
  directly behind the 802.11 header. With MFP the CCMP header is in between, so it never recognised
  them, and it sent its own unprotected. No block ack session, no A-MPDU.
- **Firmware patch** (`tools/wifi/`): finds the category in protected frames, and sends its own through the
  crypto engine. The driver detects the patch by a marker in the file (`0116`); with the original firmware
  it doesn't offer A-MPDU on MFP links, as before.
- **Driver:** the bus was only about half busy, the rest was one thread doing everything in turn. Now
  `rx_thread` hands frames to mac80211 in a second thread, with GRO (`rx_gro`); the bus thread runs
  with realtime priority (`bh_rt`) and sends up to 16 frames per receive check (`tx_burst`).
- **"missed interrupt":** the port L pins sampled interrupts at 32 kHz; `input-debounce = <1>` (`0109`).
- **SDIO:** 50 MHz, 4 bit is the limit. The card reports no UHS modes, 60 MHz brings nothing and 75 MHz
  hangs the chip.
- **Limit now:** air time. UDP reaches 85-87 Mbit/s receive and 83-84 send with 26-28 % channel load
  from other traffic.
- **Tests:** 10 minutes in both directions with checksums, reconnects, suspend while sending, restarts.
  Not tested: other access points, use over many hours.
- Sending while receiving at full speed is slower (about 19 + 65 Mbit/s).

Setup: iperf3 to the wired laptop (192.168.1.132), 2.4 GHz ch1, 20 MHz, MCS7, -36 dBm.

## Bottleneck
TX was never aggregated. `xradio_is_ht()` tested `ht_oper.channel_type`, which is never
set, so `priv->htcap` stayed false and the "enable block ack" step after association was
skipped. Firmware BA policy read back (new debugfs `block_ack`): tx 0x00, rx 0xb1, and the
firmware A-MPDU counters showed `tx_ampdus 0`.

Evidence before the fix (ftrace + temporary counters in bh.c/wsm.c):
- CPU 95% idle, bh never saturated, SDIO write ~90 us per frame, hw_bufs_used avg 10 (TCP)
  or 31 (UDP flood: firmware-bound at ~1250 frames/s, not host-bound).
- TX confirms: every frame rate index 21 (MCS7), flags 0 (no aggregation), ~760 us of
  firmware time per frame; AP does not advertise short slot, so every lone frame pays
  long-slot contention (~220 us) plus preamble/SIFS/ACK.
- Ruled out as bottleneck: SDIO bus, bh loop/batching, IRQ latency (3 "missed interrupt"
  per minute at most), rate selection (MCS7), retries (~6-8%).

After the fix: firmware reports ~8 MPDUs/A-MPDU, TX 25-29 Mbit/s typical (best 32),
RX 27-30 Mbit/s (was 19-21). CPU: bh stays under ~10%.

## HT40 + short GI (2026-11-07, patches 0071-0072)
The router's 2.4 GHz radio went to 40 MHz (home-ssid and home-ssid-mlo on ch 1, secondary above).
- Caps: SUP_WIDTH_20_40 + SGI_20/40. Join PHY mode word carries width (bits 4-5 = 2) and
  primary position (bit 6; secondary above = 1) from `hw->conf.chandef`; the association
  mode must keep the join's width. Evidence: join 20/assoc 40 and join 40/assoc 20 both
  gave an associated link that passed no traffic (no DHCP lease); consistent words work.
- TX status: the confirm's six rate entries are now passed to mac80211 one-to-one with
  BW/SGI flags (before they were folded to 20 MHz indices, iw showed MCS7 65 Mbit/s).
- Result on home-ssid (40 MHz): TX 25-29 -> 29.5-31.8, RX 27-30 -> 35-38 Mbit/s; iw shows
  `MCS 7 40MHz short GI` 135-150 Mbit/s. Rates are no longer the limit (CPU idle,
  SDIO 50 MHz 4-bit); the ceiling is firmware/host per-frame cost.
- Narrowing: with `disable_ht40=1` in the network block (mac80211 joins at 40 then narrows
  to 20) the link works, 20 MHz MCS7, TX/RX 24-29 Mbit/s. A true 20 MHz-only AP joins
  with the old 20 MHz word (not testable here, router unchanged).
- WPA3 (home-ssid-mlo, SAE, MFP required): still slow with HT40 (TX 3.3-12, RX 10-12 Mbit/s,
  UDP 60M offered -> 77% loss at device), same as at 20 MHz. A-MPDU works (4 MPDUs/A-MPDU,
  MFP yes, rates MCS7 40MHz SGI, retries ~7%), power save off makes no difference. Ping
  latency avg 65 ms (max 347) vs 11 ms on home-ssid, sometimes multi-second TX stalls. IGTK
  rejected (`key->cipher unknown`, software BIP). Not caused by the HT work; open.
  Next: sniff home-ssid-mlo to see whether the loss is AP-side (virtual BSS) or key/PS related;
  compare with another client on the same SSID.

## Open leads
- About 1 in 10 TX runs stalls for a few seconds (0.00 Mbit/s intervals) or runs at 2-4
  Mbit/s; it also happened before the fix (baseline "2.7"). Not tied to idle time. Next
  step: sample `debugfs/xradio/txstate` and `ampdu_counters` (implicit_bar_fail) during
  a stall; try `ampdu_len` (MIB 0x000a) and `block_ack` toggling live.
- sunxi-mmc logs "data error, sending stop command" ~1 per minute under load, no xradio
  error follows (likely the silently retried control-register read in bh); check
  phase delays.
- `ba_tid_mask` 0xB1 ("HW limitation") unchanged; 0x3F untested.

Logs: tests/results-20261107/wifi/.

## WPA3 (SAE + MFP) performance: open (2026-11-07)

Measured on home-ssid, 40 MHz + SGI, same AP (UniFi U7 Pro XG):

| | WPA2-PSK | WPA3-SAE (MFP required) |
|---|---|---|
| TX / RX (iperf3) | ~31 / ~40 Mbit/s | ~14 / ~14 Mbit/s |
| Ping to the gateway | 11-17 ms | 70-150 ms, spikes to 460 ms, loss |

home-ssid-mlo (WPA3-only, MLO) behaves the same, so MLO is not the cause.

Attempted port of the vendor PMF support (linux branch `wip-xr829-pmf`, not merged):
- IGTK in firmware (key type 8) and the PROTECTED_MGMT_POLICY MIB.
- MMIE / multicast robust-mgmt TX.
- Ignoring unprotected deauths.

Results:
- **policy off, IGTK uploaded:** connects, no improvement.
- **protectedMgmtEnable=1:** connects, TX works, but AP-to-STA unicast data stops reaching the host after DHCP. This is the same with every policy-bit combination and with mac80211 ADDBA handling left on. The AP's protected ADDBA requests do decrypt; the AP then sends a BAR about every second.

Next lead: AP-initiated BA session / PN state in the firmware with PMF on. That needs an over-the-air capture (frame headers and BA/BAR timing are visible even when encrypted). Logs: tests/results-20261107/wifi/pmf-*.log.

Recommendation until then: use WPA2 (the home-ssid mixed-mode SSID) on this device.

## Hotspot / AP mode (2026-11-08)

`/root/ap-up.sh` (rootfs/root) runs an AP-only hotspot: SSID `trimui-ap`, WPA2, channel 1, DHCP via dnsmasq on 10.66.0.0/24, no NAT. The passphrase is generated once into /etc/hostapd/ap.pass. `ap-up.sh stop` reconnects the station.
- Verified: a phone associated, got a DHCP lease and answered pings (3/5, 9-93 ms, phone power save).
- xradio only accepts its two registered MACs (wlan0's and wlan0's + 1), so ap0 uses MAC + 1, and the BT address moved to MAC + 2.
- The AP comes up at 20 MHz even with `ht_capab=[HT40+]` (the hostapd HT40 setup reports "Could not configure driver mode").
- **Station + AP concurrently (2026-11-08, fixed):** root cause was `wsm_start()` always sending the 20 MHz PHY mode word. With wlan0 joined at HT40 (secondary above), starting the AP told the firmware to run 20 MHz, which retuned the shared radio away from the station's 40 MHz channel; wlan0 stayed associated but passed no traffic (8/8 ping loss on the old kernel, A/B in tests/results-20261108/wifi-concurrency/run7*). The start word now comes from `wsm_phy_mode_cur()` (the shared mac80211 chandef, the same word as the join). Result with ap0 up on home-ssid's channel: ping 0% loss, iperf3 TX ~32 / RX ~33-36 Mbit/s, hostapd `state=ENABLED`. `ap-up.sh start --keep-sta` follows the station's channel. hostapd's own OBSS scan falls back to a 20 MHz AP (a neighbour BSS on ch 6 overlaps the secondary channel); the AP at 20 MHz inside the station's 40 MHz channel context works. AP-only is unchanged.
## SDIO "data error, sending stop command" (2026-11-08)
About 4 per 120 s of iperf load at 50 MHz SDIO; they are retried transparently (no driver error, no throughput collapse). A 40 MHz cap (max-frequency on &mmc1) gave 1 per 120 s but cost ~10 % throughput, so it was reverted. Left as is.

- Station + AP verified with a real client (2026-11-08, kernel #53): a phone on trimui-ap (10.66.0.x lease, signal -40 dBm) answered 14/15 pings (avg 91 ms, phone power save), while wlan0 pinged the gateway 15/15 (avg 13 ms) at the same time.

## WPA3 root cause found (2026-11-21, ROCKNIX, kernel 7.3.4)

Air capture (`tools/wifi_air_capture.sh`, Intel 8260 in monitor mode; captures in
`tests/results-20261121/wifi/`):

- With MFP the AP's ADDBA requests are CCMP-protected (53 bytes on air). With the firmware PMF
  policy off the firmware drops them silently: they never reach the driver (logged at the top
  of `xradio_rx_cb`), and nobody answers. The AP retries about once a second and holds the
  downlink frame for its ~100 ms ADDBA timeout each time. That's the 35-116 ms average /
  up to 400 ms downlink latency; uplink-initiated pings look fine. Power save is not involved.
- With the policy on, the firmware forwards the protected ADDBA (decrypted, IV kept) but still
  doesn't answer it. `xradio_tx_h_action` read the category at offset 24, which is IV space on a
  protected frame, so mac80211's own response was sent: the AP then ran BA sessions that the
  firmware doesn't know about, and unicast RX died (the 11-07 "policy on" failure; the vendor
  driver has the same offset bug).
- Policy on + filter reading the category after the IV + RX BA declined on MFP links
  (mac80211 sends the decline): downlink latency 9-16 ms avg (max ~60), RX 18 Mbit/s.
  Bulk TX stalled 5/5, which looked like the firmware dropping downlink ACKs. **That was
  wrong:** a device-side TCP trace (`rocknix_a133_port/tcpsniff.py`, no tcpdump on ROCKNIX)
  showed one segment (952 B payload) retransmitted forever, with every copy failing in the
  firmware with status 1 and `ackFailures 0`, so it never went on air.

## TX stall root cause: stale header after skb_padto (2026-11-21, fixed)

`xradio_tx_h_skb_pad()` used `skb_padto()`. A cloned skb (TCP keeps a clone for
retransmission) or one without tailroom gets a new data buffer, but `xradio_tx()` kept its
`wsm`/`hdr` pointers. The HT40 API conversion then rewrote the *old* buffer, so the firmware
got the legacy TX header (maxTxRate 0x15, flags 0xd8, htTxParameters 1 instead of
DataOffset/TxRateEntry/policy) and rejected it with status 1 on every retry. UDP and ping
(not cloned) never hit it; a UDP size sweep at the same frame length passed. This is also
the "about 1 in 10 TX runs stalls" seen on WPA2 above. Fix: pad in place via
`pskb_expand_head()` and reload the pointers (this also removes a double free on the error
path).

## WPA3 final state (2026-11-21)

Branch `xr829-pmf` (on top of the tsp-wip base 6ceb025b0), two commits:
1. `wifi: xradio: Reload header pointers after padding a reallocated skb`
2. `wifi: xradio: Handle block ack on MFP (WPA3) links`: PMF policy (enable, unprotected
   allowed, enc auth) set at association when the AP sta has `mfp`, cleared otherwise; only
   *unprotected* BACK frames dropped (category read after the IV); RX BA declined on MFP links;
   firmware TX BA mask 0 on MFP links.

Results on the home AP (WPA3 SAE, MFP required, HT40 ch1), python socat tools:

| | before | after |
|---|---|---|
| Downlink ping avg / max | 35-116 / 400 ms | 10-13 / <100 ms |
| TX | 3/5 runs ~11 Mbit/s, rest stalled | 6/6 + 8/8 runs, 12-15 Mbit/s |
| RX | 14-19 Mbit/s | 17-19 Mbit/s |

Why not WPA2 speed (~30/35 Mbit/s with A-MPDU): the firmware only delivers A-MPDU data for
sessions it negotiated itself, and it never processes protected ADDBA frames in either
direction:
- Accepting RX BA in mac80211 with firmware-encrypted mgmt frames: the AP sets up the session
  and sends A-MPDUs (`ampdu_counters` rx_ampdus rising), but `udata_in` stays flat. The link is
  dead.
- Same with mac80211-encrypted mgmt (`IEEE80211_KEY_FLAG_SW_MGMT_TX`): the AP never accepts
  the response and keeps re-sending ADDBA.
- Firmware TX BA on MFP: no aggregated TX confirms at all, latency worse.
- IGTK uploaded to the firmware (`WSM_KEY_TYPE_IGTK_GROUP`, as wfx does), all policy-bit
  combinations: no change.
- No host API to install a session: `WSM_MIB_ID_BLOCK_ACK_INFO` (0x100D, "test only") reads 4
  bytes of buffer-size config (`10 04 00 00`). No newer fw_xr829.bin found (ours:
  XR_C09.08.52.73, same md5 as stock).
Closing the remaining gap would need firmware changes (RE of the fw BA state machine).
Experiment switches (`dbg_flags`, raw `mib` debugfs file, TX/RX counters) are kept in the
linux branch `wip-xr829-pmf-addba` HEAD; harness: `rocknix_a133_port/pmf_matrix.sh`.
