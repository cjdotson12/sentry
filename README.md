# Sentry

**See what's on your network and what your machine is talking to, without learning security tools.**

![Sentry checking the devices on a home network](docs/screenshot.png)

Sentry is a desktop app for [Omarchy](https://omarchy.org) that runs the standard tools security people
use (`nmap`, `nmcli`, `ss`) and explains what they find in plain words. It shows what each device is,
what it leaves open, and whether you should worry. You never type a command.

It looks and feels like a terminal UI, and it follows your Omarchy theme, font and language as they
change.

## Features

- **Scan my network:** finds every device on your network, names its maker, and marks devices Sentry
  has never seen before.
- **Exposure check:** shows what each device leaves open on the 100 most common ports, with a risk
  rating and a sentence on what it means.
- **Network map:** shows your devices around the router, colored by risk.
- **Wi-Fi survey:** rates nearby networks' security (open, WEP, WPA2, WPA3) and shows how crowded each
  channel is.
- **Live traffic:** shows which apps on this machine talk to which servers, and flags unusual ports.
- **Listening ports:** shows what this machine exposes, and whether your network can reach it.
- **Admin scans:** optional. They find quiet devices and guess operating systems, through a locked-down
  helper.
- **Command line:** `--json` output for scripts.

| Home | Network map | Wi-Fi & traffic |
| --- | --- | --- |
| ![Home](docs/home.png) | ![Map](docs/map.png) | ![Wi-Fi & traffic](docs/wifi.png) |

*The screenshots show made-up devices and networks.*

## Install

Sentry is built for Omarchy and other Arch-based systems.

```sh
git clone https://github.com/cjdotson12/sentry.git
cd sentry
bin/install
```

`bin/install` builds the app, packages it, and installs it with pacman, which asks for your password.
Sentry then appears in the app launcher.

If the build complains about missing tools, install them and run `bin/install` again:

```sh
sudo pacman -S --needed base-devel qt6-base qt6-declarative qt6-wayland nmap iproute2 networkmanager polkit
```

To uninstall:

```sh
sudo pacman -R sentry
```

## Getting started

1. Open Sentry: press `Super + Space`, type **Sentry** and press Enter. You can also run `sentry` in a
   terminal.
2. Press `2`, then `Space`, to scan your network. It takes a minute or two.
3. Use `j` / `k` (or the arrow keys) to pick a device. The right pane shows what it exposes and what to
   do about it.
4. Press `m` to see the network as a map.
5. Press `3` for Wi-Fi & traffic: nearby networks, and the apps on this machine that are talking to the
   internet.
6. For a deeper scan, press `a` before `Space`. Your system asks for your password once.

Press `?` at any time to see every key. Press `c` to see the exact commands Sentry runs, if you're
curious.

> **Only scan networks you own or have permission to test.** Sentry only scans private networks this
> machine is directly connected to. It refuses public addresses and other networks.

## Keys

| Key | Does |
| --- | --- |
| `1` `2` `3` | Home, Network, Wi-Fi & Traffic |
| `Tab` / `Shift+Tab` | Next / previous pane |
| `j` `k` / `↑` `↓` | Move through a list |
| `Space` | Run this view's scan or refresh |
| `Enter` | Open a goal, or check the selected device |
| `x` | Stop the running scan |
| `a` | Use admin rights for deeper scans |
| `m` | Switch between device list and map |
| `/` | Filter devices (`Esc` clears) |
| `c` | Show the commands Sentry runs |
| `i` | Install missing tools |
| `?` | Show all keys |
| `q` | Quit (asks first while a scan runs) |

## Reading the results

| Tag | Meaning |
| --- | --- |
| `OK` | Nothing risky open. |
| `INFO` | Normal background services, like device discovery. |
| `CHECK` | Fine if you expect it. Make sure it has a real password and isn't open to the internet. |
| `RISK` | Something you should fix, such as unencrypted logins or a database with no password. |
| `NEW` | A device Sentry hasn't seen in any earlier scan. |

## Command line

The same scans work without a display:

```sh
sentry scan [--admin] [--json]   # devices and what they expose
sentry wifi [--json]             # nearby Wi-Fi networks
sentry connections [--json]      # connections and listening ports
```

Each command exits 0 on success and 1 on failure, and prints errors on stderr.

## How admin scans stay safe

The app never runs as root. Deeper scans go through `sentry-helper`, a small program that polkit runs
as root after asking for your password. The helper:
- accepts only two fixed requests;
- builds the `nmap` command line itself;
- refuses any target that isn't a private address on one of this machine's networks.

## Development

Sentry is C++ and Qt Quick, built with qmake6 and make.

```sh
bin/build      # builds build/sentry and build/sentry-helper
build/sentry   # runs it without installing (admin scans need the installed package)
bin/test       # runs the unit tests offscreen
```

| Where | What |
| --- | --- |
| `src/*.cpp` | Scanning, parsing, scope checks and models |
| `src/*.qml` | The UI |
| `src/catalog/` | The plain-language explanations for ports and Wi-Fi security |
| `src/i18n/<code>.json` | Translations, keyed by the English text |

Contributions are welcome: more port explanations, more languages, or new checks.

## License

MIT. The theme and translation code follows Omacut and Monologue by David Heinemeier Hansson, also
MIT.
