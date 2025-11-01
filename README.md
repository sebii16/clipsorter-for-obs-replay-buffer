# Clipsorter for OBS Replay Buffer

**This program watches your clip folder for newly added clips and automatically moves them into the correct subfolder based on the focused window.**

I made this for **personal use**, so it's not perfect and there might be an OBS plugin for this, but maybe someone finds it useful.

## Installation

### Option 1 - Prebuilt Binary
You can download a **precompiled executable** from the **[Releases](https://github.com/sebii16/clipsorter-for-obs-replay-buffer/releases)** page.


### Option 2 - Build It Yourself
```
git clone https://github.com/sebii16/clipsorter-for-obs-replay-buffer.git
cd .\clipsorter-for-obs-replay-buffer
```

- Using **nmake**
```
nmake
```

### Running

- Simply run the program like this:
```
.\clipsorter.exe
```
Your **clip folder should automatically get detected**, if it doesn't you can change it in the created **config file (clipsorter.ini).**
