# Ore16

Searches for a Minecraft Bedrock seed where all 8+8 ore variants form one face-connected cluster.

| Seed                  | TP                       |
|-----------------------|--------------------------|
| `259631988522814706`  | `/tp 353397 10 -295582`  |

## Usage

```sh
# lower 32 bits that can hold P
./place 3945236191 1800000 2250000
# 3869938 22086 -18475 353393 3 -295584 0.0131

# upper 32 bits
./verify 3869938 22086 -18475 353393 3 -295584 60400000 100000
# 259631988522814706 65

# confirm on BDS
python tools/check_bds.py <bedrock-server folder> 259631988522814706 259631988522814706.txt
# 259631988522814706: 56 connected ore blocks, 16 of 16 variants
```

## Build

Requirements: g++ (C++20), GNU make and Python 3.

Terrain comes from [ChunkSampler](https://github.com/FragrantResult186/ChunkSampler) and biomes from [cubiomes-bedrock](https://github.com/FragrantResult186/cubiomes-bedrock), both included as submodules. `make` builds cubiomes as well.

```sh
git clone --recursive https://github.com/FragrantResult186/Ore16.git
cd Ore16
make
```
