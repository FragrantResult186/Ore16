import os
import re
import shutil
import subprocess
import sys
import threading
import time

ORES = ['Coal', 'Iron', 'Copper', 'Gold', 'Redstone', 'Lapis Lazuli', 'Diamond', 'Emerald']
ANSWER = re.compile(r'(?:block at|found the block at) (-?\d+), ?(-?\d+), ?(-?\d+)(?: is (.+?) \(expected|\.)')
WORLD = 'orecheck'


def configure(bds, seed):
    path = os.path.join(bds, 'server.properties')
    text = open(path, encoding='utf-8').read()
    for key, value in (('level-seed', seed), ('level-name', WORLD)):
        text = re.sub(rf'(?m)^{key}=.*$', f'{key}={value}', text)
    open(path, 'w', encoding='utf-8').write(text)
    shutil.rmtree(os.path.join(bds, 'worlds', WORLD), ignore_errors=True)


class Server:
    def __init__(self, bds):
        self.process = subprocess.Popen([os.path.join(bds, 'bedrock_server.exe')], cwd=bds, stdin=subprocess.PIPE,
                                        stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        self.lines = []
        threading.Thread(target=self.read_output, daemon=True).start()
        while not any('Server started' in line for line in self.lines):
            time.sleep(0.1)

    def read_output(self):
        for line in self.process.stdout:
            self.lines.append(line.decode(errors='replace'))

    def send(self, command):
        self.process.stdin.write((command + '\n').encode())
        self.process.stdin.flush()

    def stop(self):
        self.send('stop')
        self.process.wait()

    # blocks of unloaded chunks give no answer: ask again until every block answers
    def blocks(self, points):
        found = {}
        while len(found) < len(points):
            start = len(self.lines)
            for p in points:
                if p not in found:
                    self.send('testforblock %d %d %d air' % p)
            time.sleep(3)
            for line in self.lines[start:]:
                if m := ANSWER.search(line):
                    found[tuple(map(int, m.group(1, 2, 3)))] = m.group(4) or 'Air'
        return found


def read_blocks(bds, seed, points):
    configure(bds, seed)
    server = Server(bds)
    xs = [p[0] for p in points]
    zs = [p[2] for p in points]
    server.send(f'tickingarea add {min(xs)} 0 {min(zs)} {max(xs)} 0 {max(zs)} {WORLD}')
    server.blocks(points)
    time.sleep(8)   # the first answers can come before the ores are placed
    blocks = server.blocks(points)
    server.stop()
    return blocks


def neighbours(p):
    x, y, z = p
    return [(x + 1, y, z), (x - 1, y, z), (x, y + 1, z), (x, y - 1, z), (x, y, z + 1), (x, y, z - 1)]


def group_of(start, ores, seen):
    group = {start}
    stack = [start]
    seen.add(start)
    while stack:
        for n in neighbours(stack.pop()):
            if n in ores and n not in seen:
                seen.add(n)
                group.add(n)
                stack.append(n)
    return group


def largest_ore_group(blocks):
    ores = {p for p, name in blocks.items() if name.endswith(' Ore')}
    seen = set()
    best = set()
    for start in ores:
        if start not in seen:
            best = max(best, group_of(start, ores, seen), key=len)
    return best


def main():
    if len(sys.argv) != 4:
        sys.exit('usage: python check_bds.py <bds dir> <seed> <cells file>')
    bds, seed, cells = sys.argv[1:4]
    points = [tuple(map(int, line.split()[:3])) for line in open(cells) if line.strip()]
    blocks = read_blocks(bds, seed, points)
    group = largest_ore_group(blocks)
    have = {blocks[p] for p in group}
    missing = [f'{variant}{ore} Ore' for ore in ORES for variant in ('', 'Deepslate ')
               if f'{variant}{ore} Ore' not in have]
    print(f'{seed}: {len(group)} connected ore blocks, {16 - len(missing)} of 16 variants')
    for name in missing:
        print(f'  missing {name}')


if __name__ == '__main__':
    main()
