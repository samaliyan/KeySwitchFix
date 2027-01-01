"""Offline edit-distance-one index. Generate with wordfreq 3.1.1."""

from pathlib import Path
import struct
import unicodedata

def signature(s):
    v=2166136261
    for ch in s:
        v=((v^ord(ch))*16777619)&0xffffffff
    return v

def block(words):
    entries=[]
    strings=bytearray()
    for rank,word in enumerate(words[:20000]):
        if not 3<=len(word)<=24 or not all(ord(c)<65536 for c in word):continue
        pos=len(strings)
        strings.extend(struct.pack('<H',rank+1)+word.encode('utf-16-le')+b'\0\0')
        variants={word,*(word[:j]+word[j+1:] for j in range(len(word)))}
        variants.add(''.join(c for c in unicodedata.normalize("NFD",word) if not unicodedata.combining(c)))
        entries.extend((signature(v),pos) for v in variants)
    return struct.pack('<I',len(entries))+b''.join(struct.pack('<II',k,v) for k,v in sorted(entries))+strings
