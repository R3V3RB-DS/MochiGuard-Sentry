#!/usr/bin/env python3
"""Runs the whole program on a computer, photographs its screens and makes the pictures and moving pictures in docs/.

  tools/host.sh has to have been run once for each version, so that both programs are there. Needs Pillow and ffmpeg.
  tools/screens.py WORK CAT_PROGRAM CAT_CARD DOG_PROGRAM DOG_CARD [shots|sheets]     a card is the folder with its .pak files
"""
import os, subprocess, sys
import random, shutil
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, features

FIGHT = 18  # the first picture after the alert is gone

PAR='\n'.join(f'wear {c} {f} {t}\nrun 250\nfilm pa{i:02d} 12' for i,(c,f,t) in enumerate([(0,2,0),(6,17,48),(9,25,13),(1,11,30),(20,7,4),(11,13,2),(17,43,29),(3,9,45),(13,37,32),(2,3,31),(4,36,40),(19,12,14)]))
S={
'red':"online 1\nrun 500\njoins 0\nrun 9000\nlearned\nportscan\nrun 1500\nshot red\nalertbutton 0\nrun 1000\nshot red2",
'parade':PAR,
'filmfight':"flood 260\nrun 800\nalertbutton 0\nrun 1200\nfilm ff 130",
'filmdate':"peerfit 8\nbuddy 1\nrun 2500\ntap 120 232\nrun 1500\npeerfit 18\ndog 6\nrun 2500\npeerfit 117\ndog 4\nrun 3000\nknob 0 4\nrun 1500\npeermood 3\nknob 3 6\nrun 500\nfilm fd 90",
'filmhome':"film fh 120",
'home':"run 2000\nshot home\ndouble\nrun 900\nshot menu",
'hunt':"double\nrun 900\nmenu 0 9\nrun 9000\nshot hunt\nhuntit\nrun 200\nrow 1\nrun 6000\nshot hunting",
'track':"tracker\nrun 12000\nshot tracker\nalertbutton 0\nrun 5000\nshot foxhunt",
'trackers':"tracker\nrun 12000\nalertbutton 2\nrun 20000\ndouble\nrun 900\nmenu 1 9\nrun 5000\nshot trackers",
'radar':"tracker\nrun 12000\nalertbutton 2\nrun 20000\ndouble\nrun 900\nmenu 3 9\nrun 9000\nshot radar",
'sweep':"double\nrun 900\nmenu 4 9\nrun 12000\nshot sweep\nrun 45000\nshot swept",
'menus':"double\nrun 900\nmenu 6 9\nrun 900\nshot tools\nmenu 5 6\nrun 900\nmenu 7 9\nrun 900\nshot play\nmenu 1 12\nrun 900\nshot games\nrun 300",
'log':"tracker\nrun 12000\nalertbutton 2\nrun 15000\nflipper -60\nrun 9000\nalertbutton 1\nrun 20000\ndouble\nrun 900\nmenu 5 9\nrun 900\nshot log",
'care':"do 1\nrun 9000\ndo 1\nrun 2500\nshot care",
'bath':"do 1\nrun 2500\nknob 0 7\nrun 2500\nknob 1 5\nrun 2200\nshot bath",
'style':"do 5\nrun 2500\nshot coats\ndo 6\nrun 2500\nshot fits\nknob 1 5\nrun 2500\nshot fits2\ndo 7\nrun 2500\nshot themes",
'talk':"do 16\nrun 2500\nshot talk\nknob 0 6\nrun 2500\nshot talk2\nknob 1 6\nrun 4000\nshot talk3",
'duel':"do 11\nrun 3000\nshot duel\nknob 1 4\nrun 3000\nshot duel2",
'flood':"flood 260\nrun 800\nshot flood\nalertbutton 0\nrun 1500\nshot fight1\nrun 2000\nshot fight2\nrun 2500\nshot fight3\nrun 2500\nshot fight4",
'deauth':"deauth 90\nrun 900\nshot deauth",
'flipper':"flipper -48\nrun 9000\nshot flipper",
'twin':"online 1\nrun 9000\ntwin\nrun 9000\nshot twin",
'date':"peerfit 8\nbuddy 1\nrun 2500\nshot invite\ntap 120 232\nrun 1500\nknob 0 2\nrun 5000\nshot den2\npeerfit 18\ndog 6\nrun 2500\nknob 0 2\nrun 4500\nshot den3\npeerfit 117\ndog 4\nrun 2500\nknob 0 2\nrun 4500\nshot den4\nknob 1 4\nrun 1500\nshot dategames",
'learn':"double\nrun 900\nmenu 7 9\nrun 700\nmenu 8 12\nrun 900\nshot learn\nrow 1\nrun 900\nshot lesson",
'net':"online 1\nrun 500\njoins 0\njoins 1\njoins 2\njoins 3\njoins 5\nrun 9000\nlearned\nrun 12000\ndouble\nrun 900\nmenu 6 9\nrun 600\nmenu 0 6\nrun 600\nrow 2\nrun 1000\nshot details",
'netcheck':"online 1\nrun 500\njoins 0\njoins 1\njoins 2\njoins 3\njoins 5\nrun 20000\nlearned\nrun 30000\ndouble\nrun 900\nmenu 6 9\nrun 600\nmenu 0 6\nrun 600\ntap 215 14\nrun 20000\nshot netcheck\nrun 330000\nshot netcheck2",
'bath':"do 1\nrun 2500\nknob 0 7\nrun 2500\nknob 1 5\nrun 2200\nshot bath",
'hunt2':"gap 9\nfollow\nflipper -74\nrun 7000\nshot cold\nflipper -60\nrun 6000\nshot warm",
'eat':"do 2\nrun 2500\nshot food\nknob 2 6\nrun 2000\nshot eat",
'grow':"do 0\nxp 2000\nrun 2500\nshot grow1\nrun 2000\nshot grow2",
}
WORK, *ARGS = sys.argv[1:]
PROGRAM, CARD = {'c': ARGS[0], 'd': ARGS[2]}, {'c': ARGS[1], 'd': ARGS[3]}
DOCS = Path(__file__).resolve().parents[2] / 'docs'
FONT = str(Path(__file__).resolve().parents[2] / 'art/yoru/v1/fonts/fredoka600.ttf')


def job(a):
    kind, name = a
    out, pak = f'{WORK}/{kind}', CARD[kind]
    os.makedirs(out, exist_ok=True)
    wear = {'c': 'wear 0 255 0', 'd': 'wear 4 113 48'}[kind]
    script = '\n'.join(['card ' + ' '.join(f'{pak}/sentry{n}.pak' for n in ('', 2, 3, 4)), f'guests {pak}/guests.pak', f'words {pak}/words.pak', 'hour 15', 'named', 'age 1 1',
                        'gap 9', 'wifi', 'xp 200', 'run 30000', 'xp 200', 'run 20000', wear, 'run 7000', S[name]]) + '\n'
    r = subprocess.run([PROGRAM[kind], out, '240', '320'], input=script, text=True, capture_output=True, env={**os.environ, 'ASAN_OPTIONS': 'detect_leaks=0'}, timeout=500)
    return f'{kind} {name} {r.returncode} ' + ' '.join(l.strip() for l in (r.stdout + r.stderr).split('\n') if '!' in l or 'rror' in l)[:300]


SHEETS = {
    'alerts': ('It tells you the moment something is wrong', 'Red for an attack, amber for something to look at. In plain words, with what to do.', 4, [
        ('c/red', 'Port scan'), ('c/flood', 'Bluetooth pop-up flood'), ('c/deauth', 'WiFi deauth attack'), ('c/tracker', 'AirTag and other trackers'),
        ('d/flipper', 'Flipper Zero nearby'), ('d/fight3', 'Spots the attack'), ('d/fight4', 'Fights it off'), ('c/log', 'Everything is logged')]),
    'tools': ('A pocket toolkit for home network security', 'Everything works on the screen. No phone or computer needed.', 4, [
        ('c/menu', 'Guard menu'), ('c/hunt', 'What sends a signal now'), ('c/foxhunt', "Cat's eyes hunt"), ('d/foxhunt', 'Sniffing nose hunt'),
        ('c/radar', 'Radar'), ('c/swept', 'Full sweep'), ('c/netcheck', 'WiFi check for open ports'), ('d/details', 'Who is on your WiFi')]),
    'care': ('A virtual pet that guards you', 'Feed it, wash it, play with it, dress it up, and watch it grow.', 4, [
        ('c/home', 'Home screen'), ('c/care', 'Care'), ('d/food', 'Ten kinds of food'), ('c/bath', 'Bath time'),
        ('d/fits', 'Outfits and collars'), ('c/talk2', 'Talk about feelings'), ('d/duel', 'Battle game'), ('c/grow2', 'Growing up')]),
    'play-dates': ('Play dates between cats and dogs', 'Up to four boards find each other over Bluetooth. No app, no account, no internet.', 4, [
        ('c/invite', 'Someone is near'), ('c/den2', 'Two together'), ('c/den3', 'Cats and dogs mix'), ('c/den4', 'Four in the den')]),
}


def sheet(name, title, line, cols, cells):
    z, gap, top, cap = 2, 44, 190, 66
    w, h = 240 * z, 320 * z
    rows = -(-len(cells) // cols)
    W, H = cols * (w + gap) + gap, top + rows * (h + cap + gap)
    im = Image.new('RGB', (W, H))
    d = ImageDraw.Draw(im)
    a, b = (11, 12, 51), (52, 20, 100)
    for y in range(H):
        d.line([(0, y), (W, y)], fill=tuple(a[i] + (b[i] - a[i]) * y // H for i in range(3)))
    f = lambda s: ImageFont.truetype(FONT, s)
    d.text((W // 2, 66), title, font=f(68), fill='#ffffff', anchor='mm', features=['-liga'] if features.check('raqm') else None)
    d.text((W // 2, 138), line, font=f(34), fill='#c9c6ff', anchor='mm')
    for i, (src, text) in enumerate(cells):
        x, y = gap + i % cols * (w + gap), top + i // cols * (h + cap + gap)
        s = Image.open(f'{WORK}/{src}.png').convert('RGB').resize((w, h), Image.NEAREST)
        m = Image.new('L', (w, h), 0)
        ImageDraw.Draw(m).rounded_rectangle((0, 0, w - 1, h - 1), 26, fill=255)
        d.rounded_rectangle((x - 10, y - 10, x + w + 9, y + h + 9), 34, fill='#05060f', outline='#6b56d8', width=3)
        im.paste(s, (x, y), m)
        d.text((x + w // 2, y + h + 40), text, font=f(32), fill='#ffffff', anchor='mm')
    im.quantize(256, dither=Image.NONE).save(DOCS / f'{name}.png', optimize=True)


def film(name, kinds, frames):
    """Moving pictures of both versions beside each other, at the speed of the board."""
    tmp = Path(WORK) / 'gif'
    shutil.rmtree(tmp, ignore_errors=True)
    tmp.mkdir()
    for i, n in enumerate(frames):
        im = Image.new('RGB', (len(kinds) * 250 - 10, 320), '#0b0c33')
        for k, c in enumerate(kinds):
            im.paste(Image.open(f'{WORK}/{c}/{n}.png').convert('RGB'), (k * 250, 0))
        im.save(tmp / f'{i:04d}.png')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-framerate', '15', '-i', f'{tmp}/%04d.png', '-filter_complex',
                    'split[a][b];[a]palettegen=max_colors=160:stats_mode=diff[p];[b][p]paletteuse=dither=none:diff_mode=rectangle', str(DOCS / f'{name}.gif')], check=True)


if 'sheets' not in ARGS:
    with ThreadPoolExecutor(4) as e:
        for x in e.map(job, [(k, n) for k in 'cd' for n in S]):
            print(x, flush=True)
if 'shots' not in ARGS:
    for n, v in SHEETS.items():
        sheet(n, *v)
    film('dress-up', 'cd', [f'pa{i:02d}-{k:04d}' for i in range(12) for k in range(12)])
    film('fight', 'cd', [f'ff-{k:04d}' for k in range(FIGHT, 130)])
    film('play-date', 'cd', [f'fd-{k:04d}' for k in range(75)])
    film('home', 'cd', [f'fh-{k:04d}' for k in range(90)])
