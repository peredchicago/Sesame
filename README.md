<div align="center">

<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset="docs/banner.png">
  <img src="docs/banner.gif" alt="Sesame. On a sign-up page, the agent types the email. The Sesame window asks: Create this account with a new password? A click on Yes, and both password fields fill up with sesame seeds." width="100%">
</picture>

### Your AI agent opens the account. You click Yes.<br>It is never handed the password.

[![Download for Windows](https://img.shields.io/badge/Download_for_Windows-9678FF?style=for-the-badge)](https://github.com/peredchicago/Sesame/releases/latest/download/sesame.exe) [![How it works](https://img.shields.io/badge/How_it_works-17151F?style=for-the-badge)](#how-it-works) [![Its rules](https://img.shields.io/badge/Its_rules-17151F?style=for-the-badge)](#rules-it-follows) [![Its limits](https://img.shields.io/badge/Its_limits-17151F?style=for-the-badge)](#what-it-does-not-protect-you-from)

Windows 11 · written in [Blood](https://github.com/anomalyco/blood) · [MIT](LICENSE) · [Français](README.fr.md)

</div>

An agent can fill in a sign-up form, but it should not be choosing, seeing or typing your passwords. Sesame is a small Windows program that does that one step: it makes the password, keeps it, and puts it in the page after a real click from you.

## Install

1. [Download `sesame.exe`](https://github.com/peredchicago/Sesame/releases/latest/download/sesame.exe) and put it in a folder where it will stay. There is nothing else to install.
2. Double-click it and choose Yes: it copies the instructions for your agent, with the right path in them.
3. Paste them to your agent. It needs to be able to run a program on your PC and fill in a page in your browser.

The file is not signed, so Windows may warn you the first time: **More info**, then **Run anyway**. Its SHA-256 is on the [release page](https://github.com/peredchicago/Sesame/releases/latest). It does not update itself. To remove it, delete the file, then the passwords in the [two places](#where-the-passwords-are) where they are kept.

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

- **A real click.** Only a real click on Yes, or a real F8 press, can approve. Clicks and key presses simulated by a program are ignored. A program can still close the window.
- **The right site only.** The page must be in `https` on the site named in the command, or one of its subdomains. `example.com.trap.net` is refused.
- **Password fields only.** It never writes in a visible text field.
- **Saved before it is typed**, so no account is created with a lost password. The saved password is never replaced.
- **No network code.** While waiting for the click, it had no connection open.

If a page has too many password fields to be sure, Sesame says so: click the right one and press F8. F8 works at any time while the window is open, in any password field on the right site. To catch that key, Sesame uses a Windows keyboard hook while its window is open: every key press goes through it, it reacts only to F8 and keeps none.

## Where the passwords are

- In the Windows Credential Manager, on lines starting with `Sesame/`.
- In `%USERPROFILE%\Sesame\mots-de-passe.txt`, so you can read them. **This file is not encrypted.** Every fill, `--login` included, writes the password back to it from the Credential Manager, so deleting a line or editing it by hand does not last.

## What it does not protect you from

Sesame keeps passwords out of the agent's conversation. It is not a sandbox.

- Any program running under your Windows account can read that file and those credentials. So can an agent that has access to your files, if it decides to look.
- Once the field is filled in, whoever controls the browser can read it from the page.
- Captchas and SMS codes are still yours to do.
- A site that refuses 20 characters, or one of `!?#@-_`, will reject the password.
- It is a young project in a pre-alpha language, and nobody has audited it.

## Tested

The full path was run in Brave, Chrome and Edge on a local test page, 22 checks each, and by hand in Brave on two real sites, sign-up then login. Other browsers are untested, not blocked. The downloadable file passed the same checks, on a single Windows 11 PC.

## Build

You need 64-bit Windows (only tested on Windows 11), Visual Studio Build Tools with the C++ workload, Clang 18 or newer, and [Blood 0.0.26](https://github.com/anomalyco/blood/blob/dev/docs/windows-bootstrap.md).

```
git clone https://github.com/peredchicago/Sesame
cd Sesame
blood test --release
blood build sesame.main -o sesame.exe
```

If Blood does not find its toolchain, set `BLOOD_TOOLCHAIN=local` and put `clang.exe` on your `PATH`.

The downloadable file is made by `bash publier.sh`, from Git Bash. Same source, but it also runs on processors without AVX2 and does not need the Visual C++ runtime.

<details>
<summary>End-to-end tests and source layout</summary>

The end-to-end tests run on a hidden desktop. They need [uv](https://docs.astral.sh/uv/) and Git Bash.

```
bash essai.sh
uv run --no-project --with websocket-client --with trustme python banc.py brave
uv run --no-project --with pillow python vue.py
uv run --no-project --with pillow python double_clic.py sesame.exe question.png
```

`essai.sh` builds a test version that accepts a simulated Yes. Never use that one for real accounts.

| File | Role |
|---|---|
| `moteur.blood` | The rules: when to write, when to refuse |
| `windows.blood`, `natif/sesame_win.c` | Window, click, fields, Credential Manager |
| `carnet.blood` | The readable file |
| `moteur_tests.blood`, `banc.py`, `vue.py`, `double_clic.py` | Tests |
| `publier.sh` | Makes the downloadable file |

Names and comments in the source are in French.

</details>

## License

[MIT](LICENSE). The downloadable file contains parts of Blood: [their licenses](licenses.txt).
