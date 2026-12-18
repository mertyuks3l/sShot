<div align="center">
<img src="data/sshot_icon.svg" alt="Sshot Icon" width="100" height="100">

# sShot 
Minimalist screenshot tool
</div>

sShot is a minimalist screenshot tool written in C using the SDL3 library. It works on both Wayland and X11. It allows users to take screenshots of their entire screen or a selected area, mark them up with rectangles, arrows and pixelated areas, save them as PNG or JPEG, and copy them to the clipboard. The application is designed to be simple, minimal and easy to use. 

## Preview
![sShot Preview](data/preview.gif)

## Index
- [Features](#features)
- [Installation](#installation)
- [Building from source](#building-from-source)
- [Usage](#usage)
- [Contributing](#contributing)
- [License](#license)

## Features
- Take screenshots of the entire screen or a selected area
- Draw rectangles and arrows, and pixelate areas to hide passwords or names
- Save screenshots as PNG or JPEG (the save dialog opens in your Pictures folder)
- Copy screenshots to the clipboard
- Command-line options for a delay, a fixed output file, and saving or copying without the editor
- Simple and easy to use interface

## Installation
Pre-built binaries(including AppImage) for sShot are available on the [Releases](https://github.com/MertYksl03/sShot/releases) page. You can download the latest release and follow the installation instructions provided in the release notes.


## Building from source
1. Install the required dependencies:
   #### On Debian/Ubuntu:

   ```bash
   sudo apt-get install build-essential pkg-config libsdl3-dev libsdl3-image-dev libnotify-dev libglib2.0-dev libx11-dev
   # for copying to the clipboard: wl-clipboard on Wayland, xclip on X11
   sudo apt-get install wl-clipboard xclip
   ```

> [!NOTE]   
> On Debian/Ubuntu, you may need to add the `experimental` repository to get the latest SDL3 packages. Or you can build SDL3 from source if you prefer. See the [SDL3 installation guide](https://github.com/libsdl-org/SDL/blob/main/INSTALL.md) for more details. 

   #### On Arch Linux:

   ```bash
   sudo pacman -S base-devel sdl3 sdl3_image libnotify glib2 libx11
   # for copying to the clipboard: wl-clipboard on Wayland, xclip on X11
   sudo pacman -S wl-clipboard xclip
   ```

2. Clone the repository:
   ```bash
   git clone https://github.com/MertYksl03/sShot.git
   ```
3. Navigate to the project directory:
   ```bash
   cd sShot
   ```
4. Build the project:
   ```bash
   make
   ```
   `make run` builds and starts sShot, `make debug` builds with all warnings as errors, and `make install DESTDIR=...` installs into a staging directory for packaging.
5. Install the binary to your system:
   ```bash
   sudo make install
   ```

## Usage
To take a screenshot, run `sshot` in your terminal or start sShot from the application menu. The screenshot opens in the editor, where you can select an area, crop it, draw on it, and then save it or copy it to the clipboard.

### Command-line options
|Option|What it does|
|-----|--------|
|`-d`, `--delay SECONDS`|Wait before taking the screenshot|
|`-o`, `--output FILE`|Save to FILE (`.png` or `.jpg`) instead of asking where|
|`-s`, `--save`|Skip the editor and save the whole screen to FILE, or to `~/Pictures/screenshot_<time>.png`|
|`-c`, `--clipboard`|Skip the editor and copy the whole screen to the clipboard|
|`-h`, `--help`|Show the help|
|`-V`, `--version`|Show the version|

For example, `sshot -d 5` opens the editor after 5 seconds, `sshot -s -o shot.jpg` saves the whole screen as a JPEG, and `sshot -c` copies it to the clipboard. These work well bound to a keyboard shortcut in your desktop or window manager.

### On Multi-Monitor Setups

>[!NOTE]   
> On multi-monitor setups, sShot captures the entire virtual screen on X11, while on Wayland it captures the monitor where the application is launched. This is due to the limitations of the Wayland protocol, which does not allow applications to capture content from other monitors for security reasons.

### Keybindings
|Key|Action|
|-----|--------|
|<kbd>Left Click</kbd>|Start selecting an area to crop (or draw, with a drawing tool)|
|<kbd>Right Click</kbd>|Crop the selected area|
|<kbd>Ctrl</kbd> + <kbd>S</kbd>|Save screenshot|
|<kbd>Ctrl</kbd> + <kbd>C</kbd>|Copy screenshot to clipboard|
|<kbd>Ctrl</kbd> + <kbd>Z</kbd>|Undo last action|
|<kbd>R</kbd>|Rectangle tool|
|<kbd>A</kbd>|Arrow tool|
|<kbd>P</kbd>|Pixelate tool, to hide part of the screenshot|
|<kbd>V</kbd>|Back to the selection tool|
|<kbd>Mouse Wheel</kbd> |Zoom in and out|
|<kbd>Esc</kbd> or <kbd>Q</kbd>|Exit the application (<kbd>Esc</kbd> while drawing drops the shape)|

## Uninstallation
To uninstall sShot, run the following command in your terminal:
1. First navigate to the project directory:
   ```bash
   cd sShot
   ```
2. Then run the uninstall command:
    ```bash
    sudo make uninstall
    ```

## Contributing
Contributions are welcome! If you have any ideas for new features or improvements, please feel free to submit a pull request or open an issue.

## License
This project is licensed under the GNU General Public License v3. See the [LICENSE](LICENSE) file for details
