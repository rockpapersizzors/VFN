

# VFN
A Visual directory switcher for terminal ,written in C++ .
Instead of typing `cd` paths , Browse your folders with the arrow keys and press **Enter** to jump there .  

![vfn browsing the home folder](<img width="787" height="297" alt="image" src="https://github.com/user-attachments/assets/29bc9523-524e-4e57-a2d9-7ddd41860b42" />)

▶**[  Watch the demo on asciinema](https://asciinema.org/a/OIJSxVPiaxuFT2kW)**


## The idea 
I daily drive linux , and `cd` -ing around was always the most annoying part for me . I was tired of typing long paths like `cd ~/projects/school/notes/physics/...` ( honestly, I was just too lazy to type full `cd` paths).
I already knew c++ and had built a few projects with it before, but i had never made something that  i'd actually use in my day-to-day life . so I looked at my problem , looked at what i knew , and built VFN. 
The name is short of Visual Folder Navigation . 

**What it does:**
- shows the folders inside  your current directory in terminal
- you move around with the arrow keys ( or vim keys for specially able people )  , open folders , go back
- press **Enter** and your shell `cd`s into the folder your picked
- works with **bash** , **Zsh** and **fish** on **Linux** and **macOS**

  ---

  ## Instructions for Setup
    
# Install 

**1. Install the  dependencies**
```bash
# Ubuntu / Debian
sudo apt install g++ cmake libncurses-dev

# Fedora
sudo dnf install gcc-c++ cmake ncurses-devel

# Arch
sudo pacman -S gcc cmake ncurses

# macOS
xcode-select --install && brew install cmake
```
**2. Build and install**
```bash 
git clone https://github.com/rockpapersizzors/VFN.git
cd VFN
cmake -S . -B build
cmake --build build
sudo cmake --install build
```

**3. Try it**
 
```bash
vfn
```
---
## Controls
 
| Key | Action |
| --- | --- |
| `↑` / `k` | Move up |
| `↓` / `j` | Move down |
| `Page Up` / `Page Down` | Jump one screen up / down |
| `Home` / `g` | Jump to the first folder |
| `End` / `G` | Jump to the last folder |
| `→` / `l` | Open the highlighted folder (look inside it) |
| `←` / `h` / `Backspace` | Go up to the parent folder |
| `Enter` | **Go** to the highlighted folder (`cd` into it) and exit |
| `.` | Stay here: `cd` into the folder you are currently viewing and exit |
| `q` / `Esc` / `Ctrl+C` | Quit without changing folder |

**Good to know:**
 
- Only folders are listed (no files), sorted A–Z, ignoring upper/lower case.
- Hidden folders (names starting with `.`) are not shown.
- When you go up with `←`, the folder you just came from stays highlighted.
- If a folder can't be opened (e.g. no permission), VFN shows an error line instead of crashing.
 
---

**Browsing your home folder:** the current path is at the top, the controls right under it.
 
![vfn browsing the home folder](images/browse.png)
 
**Opened `projects/` with `→`**, highlighting `website/`:
 
![vfn inside the projects folder](images/inside-folder.png)
 
**After pressing Enter:** the shell is now in `~/projects/website`.
 
![shell after choosing a folder with vfn](images/shell-cd.png)


 ## Tech stack
 
| Part | What I used |
| --- | --- |
| Language | **C++17** |
| Folder listing | `std::filesystem` (C++17 standard library) |
| Terminal UI | **ncurses** |
| Build system | **CMake** (3.16+) |
| Shell integration | Small bash / zsh / fish functions, printed by `vfn init <shell>` |
| CI / releases | **GitHub Actions**: builds Linux x86_64/arm64 and macOS arm64/x86_64 binaries on every `v*` tag |
| Demo | asciinema |


## Problems and struggles
 
### 1. Making `cd` actually work
 
 **a program can't change the current folder of the shell that started it**. Every program runs as a child process, and when it exits, its folder change disappears with it. That's also why `cd` is built into the shell and not a separate program.
 
The fix was to let the **shell** do the `cd`: VFN prints the path, and a small shell function catches it and runs `cd`. The function is build into the program itself, so setup is just one line: `eval "$(vfn init bash)"`.

## AI disclosure
 
- **Code:** I wrote VFN myself. I used AI as a helper while building it: asking questions, getting things explained (like ncurses and CMake) and help with debugging.

- **Screenshots:** The screenshots in `images/` were made by running the real `vfn` program in a terminal and rendering its exact output to an image.
 
---

## License 

MIt

## Preview 




 




