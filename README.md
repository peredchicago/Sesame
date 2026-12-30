<div align="center">

<img src="docs/banner.png" alt="A sign-up page with the email already filled in. In the corner, the Sesame window asks: Create this account with a new password? The pointer is on the button Yes, create the account." width="100%">

# Sesame

**Your AI agent opens the account. You click Yes. It is never handed the password.**

![Windows 11](https://img.shields.io/badge/Windows-11-6A4FD0?style=flat-square) ![Written in Blood](https://img.shields.io/badge/written_in-Blood_0.0.26-6A4FD0?style=flat-square) [![MIT License](https://img.shields.io/badge/license-MIT-1D1A26?style=flat-square)](LICENSE)

[How it works](#how-it-works) · [Rules](#rules-it-follows) · [Limits](#what-it-does-not-protect-you-from) · [Build](#build) · [Français](README.fr.md)

</div>

An agent can fill in a sign-up form, but it should not be choosing, seeing or typing your passwords. Sesame is a small Windows program that does that one step: it makes the password, keeps it, and puts it in the page after a real click from you.

## How it works

1. The agent fills in the page (name, email) and runs:

   ```
   sesame --create example.com you@example.com "Tab title"
   ```

2. A small window asks you. You click **Yes, create the account**.
3. Sesame brings the tab forward, makes a 20-character password, saves it, and fills in the password field and its confirmation.
4. The agent reads `filled (fields: 2)`, never the password, and submits the form.

To log in later, `--login` puts the same password back, after another click.

| Command | What it does |
|---|---|
| `sesame --create <site> <account> [tab title]` | New password, or the saved one if that account already has one |
| `sesame --login <site> <account> [tab title]` | Fills in the saved password |
| `sesame --list` | Sites and accounts, never passwords |

The browser window must not be minimized, and only one tab should carry that title.

Exit codes: `0` filled, `1` failure, `2` wrong command, `3` no answer within 10 minutes, `4` window closed, `5` nothing saved for this account.

The window and messages follow the language of Windows: French, or English for everything else. `SESAME_LANG=en` or `fr` forces one.

## Rules it follows

- **A real click.** Clicks and key presses simulated by a program are ignored.
- **The right site only.** The page must be in `https` on the site named in the command, or one of its subdomains. `example.com.trap.net` is refused.
- **Password fields only.** It never writes in a visible text field.
- **Saved before it is typed**, so no account is created with a lost password. A saved password is never replaced.
- **No network code.** While waiting for the click, it had no connection open.

If a page has too many password fields to be sure, Sesame says so: click the right one and press F8.

## Where the passwords are

- In the Windows Credential Manager, on lines starting with `Sesame/`.
- In `%USERPROFILE%\Sesame\mots-de-passe.txt`, so you can read them. **This file is not encrypted.**

## What it does not protect you from

Sesame keeps passwords out of the agent's conversation. It is not a sandbox.

- Any program running under your Windows account can read that file and those credentials. So can an agent that has access to your files, if it decides to look.
- Once the field is filled in, whoever controls the browser can read it from the page.
- Captchas and SMS codes are still yours to do.
- A site that refuses 20 characters, or one of `!?#@-_`, will reject the password.
- It is a young project in a pre-alpha language, and nobody has audited it.

## Tested

The full path was run in Brave, Chrome and Edge on a local test page, 22 checks each, and by hand in Brave on two real sites, sign-up then login. Other browsers are not supported.

## Build

You need 64-bit Windows (only tested on Windows 11), Visual Studio Build Tools with the C++ workload, Clang 16 or newer, and [Blood 0.0.26](https://github.com/anomalyco/blood/blob/dev/docs/windows-bootstrap.md). There is no ready-made download yet.

```
git clone https://github.com/peredchicago/Sesame
cd Sesame
blood test --release
blood build sesame.main -o sesame.exe
```

If Blood does not find its toolchain, set `BLOOD_TOOLCHAIN=local` and put `clang.exe` on your `PATH`.

<details>
<summary>End-to-end tests and source layout</summary>

The end-to-end tests run on a hidden desktop. They need [uv](https://docs.astral.sh/uv/) and Git Bash.

```
bash essai.sh
uv run --no-project --with websocket-client --with trustme python banc.py brave
uv run --no-project --with pillow python vue.py
```

`essai.sh` builds a test version that accepts a simulated Yes. Never use that one for real accounts.

| File | Role |
|---|---|
| `moteur.blood` | The rules: when to write, when to refuse |
| `windows.blood`, `natif/sesame_win.c` | Window, click, fields, Credential Manager |
| `carnet.blood` | The readable file |
| `moteur_tests.blood`, `banc.py`, `vue.py` | Tests |

Names and comments in the source are in French.

</details>

## License

[MIT](LICENSE)
