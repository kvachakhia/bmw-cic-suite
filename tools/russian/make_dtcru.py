"""Russian fault tables from the German ones: phrase by phrase, a line only when every phrase is known.
python make_dtcru.py <catalog/dtc dir> <out dir> <dict.tsv>... -- <SGBD>..."""
import re, sys, pathlib
args = sys.argv[1:]; cut = args.index('--')
src, out, dicts, names = pathlib.Path(args[0]), pathlib.Path(args[1]), args[2:cut], args[cut + 1:]
table = {}
for d in dicts:
    for line in open(d, encoding='utf-8'):
        if '\t' in line:
            de, ru = line.rstrip('\n').split('\t', 1)
            table[de] = ru
SEP = re.compile(r'(, |: |; | - |\(|\)|/)')
PASS = re.compile(r'[A-Z0-9_#\-\.:\* ]+|#x#?[0-9A-F#]*|0x[0-9A-F]+')
def phrase(s):
    core = s.strip()
    if not core: return s
    lead = s[:len(s) - len(s.lstrip())]; trail = s[len(s.rstrip()):]
    if PASS.fullmatch(core): return s
    digits = re.findall(r'\d+', core); key = re.sub(r'\d+', '#', core)
    ru = table.get(key)
    if ru is None: return None
    it = iter(digits)
    ru = re.sub('#', lambda m: next(it, '#'), ru)
    return lead + ru + trail
out.mkdir(parents=True, exist_ok=True)
for name in names:
    f = src / (name + '.txt')
    if not f.exists(): continue
    done = total = 0; lines = []
    for line in open(f, encoding='latin-1'):
        code, _, text = line.rstrip('\n').partition('\t')
        total += 1
        m = re.match(r'(0x[0-9A-F]{6}\s*)', text); head = m.group(1) if m else ''
        parts = SEP.split(text[len(head):]); ru = []
        for i, p in enumerate(parts):
            if i % 2: ru.append(p); continue
            r = phrase(p)
            if r is None: break
            ru.append(r)
        else:
            t = head + ''.join(ru)
            if t[len(head):len(head) + 1]: t = head + t[len(head)].upper() + t[len(head) + 1:]
            lines.append(code + '\t' + t); done += 1
    if lines: (out / (name + '.txt')).write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print(f'{name}: {done}/{total}')
