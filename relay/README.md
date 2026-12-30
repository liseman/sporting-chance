# Local wind forecasts

**Quick import** works without any other services. **Automatic email import** is optional and requires a Google Apps Script deployment under your own account. Never put Facebook, iKitesurf or Google credentials in GitHub or the display.

## Import from a phone

1. Copy one wind forecast from a Más Viento post, The Ventana View or the iKitesurf forecast. Choose sustained wind for your spot, not gust or alert threshold.
2. On the frame select **••• → Device**. While this page is open, join the same trusted home LAN and open the displayed HTTP address on your phone. Enter the temporary PIN. The page closes after five minutes or when leaving Device. Return to the tab for a new PIN.
3. Pick the source and day. Paste a single forecast like “Today 16–20 kt” or type a speed directly. Verify the interpreted number before confirming. The phone parses the text locally. Only the selected number, source, day and PIN go to the frame. The local page uses HTTP, so use it only on a trusted LAN.
4. Tap Cancel to leave settings without a restart. Tap the center of the display to see which provider supplied the daily wind. Reopen the import page to clear or replace an entry.

## Hourly iKitesurf chart from the Pro app or website

1. Open the La Ventana forecast in iKitesurf. Use knots, La Ventana time and one-hour spacing.
2. Open the frame’s **••• → Device** import page as described above. Select **iKitesurf Pro** and the local date.
3. Choose the first hour on a 24-hour clock. For instance, for 08:00 through 13:00 enter **8**, then paste or type six sustained speeds such as `9 11 14 16 19 18`. Use consecutive hours on one day, two or more readings. Skip labels and gusts. Do not use three-hour samples.
4. Confirm and close settings. The chart uses those hours for 18 hours from import. A new manual iKitesurf entry replaces the old manual entry for that date. Clear it by selecting the same source and day, then **Clear selected manual forecast**.

An imported hourly series can supply the daily value from the best adjacent pair available in the activity window when there is no higher-priority daily report. Enter the entire window for a representative daily result. The graph title identifies the hourly source separately from the day summary. A daily number alone cannot supply the graph. The frame never needs your iKitesurf credentials. Pro website access alone does not enable automatic sync.

The optional mail relay also recognizes explicitly timed text in an authorized iKitesurf forecast. It needs a local place name, forecast wording and either today or tomorrow. Use one line per hour like `09:00 14 kt`, with a minimum of two distinct hours. This is a supported input format, not a guarantee about the provider’s emails. Redeploy the updated script if using an older version.

## Automatic emails

The relay needs a Google account that allows web apps accessible to anyone with the private URL. A separate forecast-only mailbox is preferable because the read-only Gmail authorization applies to the entire mailbox. This is an optional personal deployment. It does not access Facebook posts, fetch a paid forecast through a login or send messages. No API keys from weather services are used.

1. Enable [iKitesurf forecast email alerts](https://help.tempest.earth/hc/en-us/articles/206504658-Configuring-Alerts-Devices) for the desired La Ventana station. Use forecast alerts in knots when available. Enable emails from The Ventana View or Más Viento if available. In Gmail, filter these into these exact labels. Use only senders you trust and skip unused rows.

   | Source | Gmail label | Apps Script property |
   |---|---|---|
   | The Ventana View | SC-View | VIEW_FROM |
   | Más Viento | SC-MasViento | MAS_FROM |
   | iKitesurf | SC-iKitesurf | IKITE_FROM |

2. Create a standalone Google Apps Script project. Copy [Code.gs](Code.gs) and [Parser.gs](Parser.gs) into separate script files. In Project Settings show the manifest and replace it with [appsscript.json](appsscript.json). It enables the advanced Gmail service with the gmail.readonly scope. If using your own Cloud project, also enable Gmail API there.
3. In Script Properties set each enabled property to the exact From address of a real message without its display name. Set KEY to a random 64-character secret generated with `openssl rand -hex 32`. Neither the address list nor the key belongs in the repository.
4. Deploy → New deployment → Web app, execute as yourself, access **Anyone**. Review the read-only permission before authorizing. The handler checks the secret before querying Gmail. Anyone who knows the complete secret URL can retrieve the filtered forecast numbers, and URLs can appear in logs. Do not share it. If anonymous web apps are restricted, use the local phone option.
5. Append `?key=YOUR_SECRET` to the deployment URL ending in /exec. In a private browser window check that it returns JSON with a rows array. An empty array means no usable recent forecast. An HTML login page means the ESP32 cannot access it. Select **••• → Device → Wi-Fi / media** on the frame. Choose **Sources → Email relay** to enter the address directly, or **Use phone** to open the temporary access point. If using the phone, join Sporting Chance in a private place, open http://192.168.4.1 and paste the full address into Private email relay URL. Keep the network blank to retain it and re-enter the ST- serial if filtering. Save. Enter **off** to remove the URL and archive the web app to revoke access.

The display checks the relay about every 15 minutes. It receives numbers, source IDs, local day indices and timestamps. The relay checks the sender and label and reads plain-text bodies. It requires a local place name, today or tomorrow and one unambiguous speed or range. It requires forecast wording for iKitesurf. It isolates the Más Viento section of The Ventana View and discards likely hurricane reports or descriptions of upper-level winds. Some newsletters contain commentary only. Email formats vary. This is a heuristic and can miss or misinterpret reports. Use the phone for ambiguous reports, HTML-only messages, forecast charts and posts without an email copy.

A range becomes its midpoint. Supported units include kt, knots, nudos, mph, km/h and m/s. Each day's source order is Más Viento (including the View), iKitesurf, then Open-Meteo. A manual entry outranks email within the same provider. Imports expire 18 hours after receipt or manual entry. One imported speed replaces only daily wind, hiding the unrelated model hour and gust. Tempest still drives NOW. Local lightning and model storm overrides remain independent.

For maintenance run `node tests/parser.js` and `node tests/relay.js` from the root. After changing the parser run `python3 tools/phone.py` and rebuild the sketch for the local form. Redeploy the web app for mailbox changes.
