#!/usr/bin/env python3
"""Rebuilds src/core/maker_data.h: who made a device, from the numbers it sends.

Needs `pip install bluetooth-numbers` (MIT) for Bluetooth, and the index.json of the npm package oui-data (BSD-2-Clause)
for WiFi. Usage: make_makers.py path/to/index.json
"""
import json
import os
import re
import sys

from bluetooth_numbers import company

# What people call these makers.
NICE = {"Anhui Huami Information": "Amazfit", "Woan": "SwitchBot", "Meta Platforms": "Meta", "Signify Netherlands": "Philips Hue", "GN Netcom": "Jabra",
        "GN Audio": "Jabra", "Amazon.com Services": "Amazon", "Amazon Fulfillment Services": "Amazon", "Facebook": "Meta", "Oculus VR": "Meta",
        "Meta Platforms Technologies": "Meta", "Samsung Electronics": "Samsung", "BlackBerry": "BlackBerry", "TomTom": "TomTom", "Hewlett-Packard": "HP",
        "HP": "HP", "iRobot": "iRobot", "Spectrum Brands": "Spectrum Brands", "Plantronics": "Plantronics", "Shanghai Xiaoyi": "Yi", "Tencent Holdings": "Tencent"}
TAIL = (r"[\s.,&/-]+(co|ltd|inc|llc|gmbh|corp|corporation|limited|company|incorporated|ag|ab|as|a/s|oy|bv|b\.v|s\.?r\.?l|s\.?p\.?a|s\.?a|sas|kg|oyj|pte|pty|plc|"
        r"technology|technologies|electronics|electronic|international|group|holdings?|systems?|d\.?o\.?o|s\.?r\.?o|k\.?k|kabushiki kaisha|aps|asa|nv|n\.v|"
        r"tech|solutions?|industries|industrial|products?)\.?$")


def clean(n):
    n = re.sub(r'\(.*?\)|".*?"', "", n.encode("ascii", "ignore").decode())
    n = re.split(r",|\bd\.?b\.?a\b|\bf/k/a\b|\bformerly\b", n)[0].strip(" .,-")
    while True:
        if n in NICE:
            return NICE[n]
        m = re.sub(TAIL, "", n, flags=re.I).strip(" .,-&")
        if m == n or len(m) < 2:
            break
        n = m
    n = re.sub(r"^(shenzhen|guangdong|guangzhou|beijing|shanghai|hangzhou|zhejiang|xiamen|dongguan)( city)?\s+(?=\S{3,})", "", n, flags=re.I)
    if n.isupper() and len(n) > 5:
        n = n.title()
    n = NICE.get(re.sub(r"\s+", " ", n), re.sub(r"\s+", " ", n))
    return n if len(n) <= 20 else n[:20].rsplit(" ", 1)[0]


# Makers of things found in homes, by the start of the address. The first match wins.
BRANDS = [
    ("Apple", r"^apple"), ("Samsung", r"^samsung"), ("Huawei", r"^huawei"), ("Honor", r"^honor device"), ("Xiaomi", r"xiaomi"), ("Oppo", r"\boppo\b"),
    ("Vivo", r"^vivo mobile"), ("OnePlus", r"^oneplus"), ("Realme", r"^realme"), ("Motorola", r"^motorola (mobility|\(wuhan)"), ("Nokia phone", r"^hmd global"),
    ("Nothing", r"^nothing tech"), ("Google", r"^google"), ("Nest", r"^nest labs"), ("Amazon", r"^amazon tech"), ("Blink", r"^blink by"), ("Ring", r"^ring llc"),
    ("eero", r"^eero"), ("Sonos", r"^sonos"), ("Bose", r"^bose"), ("Roku", r"^roku"), ("LG", r"^lg (elec|innotek)"), ("Sony", r"^sony"), ("Panasonic", r"^panasonic"),
    ("Philips", r"^(philips|signify|tp vision)"), ("Sharp", r"^sharp corp"), ("TCL", r"^(tct mobile|tcl)"), ("Hisense", r"hisense"), ("Vizio", r"^vizio"), ("Skyworth", r"skyworth"),
    ("Nintendo", r"^nintendo"), ("Microsoft", r"^microsoft"), ("Valve", r"^valve"), ("Meta", r"^(meta platforms|oculus)"),
    ("Intel PC", r"^intel corp"), ("Dell", r"^dell"), ("HP", r"^(hp inc|hewlett packard$)"), ("Lenovo", r"^(lenovo|lcfc)"), ("Asus", r"^asustek"), ("Acer", r"^acer"), ("MSI", r"^micro-star"),
    ("Gigabyte", r"^giga-byte"), ("Raspberry Pi", r"^raspberry"), ("PC (Realtek WiFi)", r"^realtek"), ("PC (AzureWave)", r"^azurewave"), ("PC (Liteon)", r"^liteon"),
    ("ESP32 or ESP8266", r"^espressif"), ("Tuya smart home", r"^tuya"), ("Shelly", r"^(shelly|allterco)"),
    ("iRobot", r"^irobot"), ("Roborock", r"roborock"), ("Dyson", r"^dyson"), ("Midea", r"midea"), ("Haier", r"haier"), ("Miele", r"^miele"), ("Bosch home", r"^bsh "),
    ("Whirlpool", r"^whirlpool"), ("Tado", r"^tado"), ("Ecobee", r"^ecobee"), ("Netatmo", r"^netatmo"), ("Tesla", r"^tesla"), ("Garmin", r"^garmin"), ("Fitbit", r"^fitbit"),
    ("Canon", r"^canon"), ("Epson", r"^seiko epson"), ("Brother", r"^brother ind"), ("TP-Link", r"^tp-link"), ("Netgear", r"^netgear"), ("D-Link", r"^d-link"), ("Linksys", r"^(cisco-linksys|linksys|belkin)"),
    ("Ubiquiti", r"^ubiquiti"), ("MikroTik", r"^(routerboard|mikrotik)"), ("Zyxel", r"^zyxel"), ("AVM Fritz", r"^avm"), ("DrayTek", r"^draytek"), ("Tenda", r"^tenda"), ("Mercusys", r"^mercusys"), ("Buffalo", r"^buffalo"),
    ("Synology", r"^synology"), ("QNAP", r"^qnap"), ("Western Digital", r"^western digital"), ("Cisco Meraki", r"^cisco meraki"), 
    ("Sky", r"^(sky uk|bskyb)"), ("BT or EE", r"^british tele"), ("Sagemcom", r"^sagemcom"), ("Vantiva", r"^(vantiva|technicolor|arris)"), ("Arcadyan", r"^arcadyan"), ("Askey", r"^askey"),
    ("Sercomm", r"^sercomm"), ("Hitron", r"^hitron"), ("Humax", r"^humax"), ("ZTE", r"^zte"), ("Freebox", r"^freebox"), ("Vodafone", r"^vodafone"),
]
here = os.path.dirname(os.path.abspath(__file__))
with open(sys.argv[1], encoding="utf8") as f:
    ouis = json.load(f)
brand = {}
for k, v in ouis.items():
    if len(k) != 6:
        continue
    for i, (_, pat) in enumerate(BRANDS):
        if re.search(pat, v.split("\n")[0].strip(), re.I):
            brand[int(k, 16)] = i
            break

text, where = "", {}


def at(name):
    global text
    if name not in where:
        where[name] = len(text)
        text += name + "\0"
    return where[name]


at("")
top = max(k for k in company if k < 0xF000)
names = [at(clean(company[k])) if k in company else 0 for k in range(top + 1)]
brands = [at(n) for n, _ in BRANDS]
assert len(text) < 65536
with open(os.path.join(here, "..", "src", "core", "maker_data.h"), "w") as out:
    w = out.write
    w("// Generated by tools/make_makers.py. Do not edit by hand.\n#pragma once\n#include <cstddef>\n#include <cstdint>\n\nnamespace mc {\n\n")
    w("static const char kMakerText[] =\n")
    parts = text.split("\0")[:-1]
    line = ""
    for p in parts:
        line += p.replace("\\", "\\\\").replace('"', '\\"') + "\\000"
        if len(line) > 130:
            w(f'  "{line}"\n')
            line = ""
    w(f'  "{line}";\n\n')

    def table(kind, name, items):
        w(f"static const {kind} {name}[] = {{\n")
        for k in range(0, len(items), 16):
            w("  " + ", ".join(items[k:k + 16]) + ",\n")
        w("};\n\n")
    w("// Where each maker's name starts, by Bluetooth company number.\n")
    table("uint16_t", "kCompanyAt", [str(x) for x in names])
    table("uint16_t", "kBrandAt", [str(x) for x in brands])
    w("struct BrandOui { uint32_t oui : 24; uint32_t brand : 8; };  // sorted\n")
    table("BrandOui", "kBrandOuis", [f"{{0x{o:06X}, {i}}}" for o, i in sorted(brand.items())])
    w("}  // namespace mc\n")
print(len(names), "companies,", len(brand), "address blocks,", len(text), "bytes of names,", len(text) + 2 * len(names) + 4 * len(brand), "in all")
