#!/usr/bin/env python3
"""Creates the manual as one HTML file and optionally as a PDF file.

usage: build_manual.py [--pdf <chrome>] [--source <folder>] [--title <title>] [<folder for the result>]     (default folder: build)

--source and --title are used for the manual of pyCMPL, which has the same structure. The name of the files comes from the title.
"""
from html import unescape
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
STYLE = '''
@page { size: A4; margin: 18mm 16mm 20mm; @bottom-center { content: counter(page); font: 8pt sans-serif; color: #5a6672 } }
@page :first { @bottom-center { content: none } }
body { font: 10.5pt/1.5 "Liberation Sans", Arial, sans-serif; color: #1c2530; max-width: 48em; margin: 0 auto; padding: 0 1em }
h1 { font-size: 20pt; border-bottom: 2px solid #2b5c8a; padding-bottom: 4px; break-before: page }
h1.title { font-size: 32pt; margin-top: 35vh; break-before: auto }
h2 { font-size: 14.5pt; margin-top: 1.6em; color: #2b5c8a } h3 { font-size: 12pt } h4 { font-size: 11pt }
h1, h2, h3, h4 { break-after: avoid }
a { color: #2b5c8a; text-decoration: none }
pre { background: #f4f6f8; border: 1px solid #dde3e9; border-radius: 4px; padding: 8px 10px; font: 8.4pt/1.4 "DejaVu Sans Mono", Menlo, monospace; overflow-x: auto; break-inside: avoid }
pre.wide { font-size: 6.4pt; white-space: pre-wrap } pre.long { break-inside: auto }
code { font-family: "DejaVu Sans Mono", Menlo, monospace; font-size: .86em; overflow-wrap: break-word } pre code { font-size: inherit }
table { border-collapse: collapse; margin: 1em 0 } tr { break-inside: avoid }
th, td { border-bottom: 1px solid #d5dbe1; padding: 3px 10px; vertical-align: top } th { border-bottom: 2px solid #2b5c8a; text-align: left }
math[display=block] { margin: 1em 0 }
.toc { list-style: none; padding: 0; columns: 2; column-gap: 8mm; font-size: .92em } .toc li { margin: .25em 0 } .toc ul { list-style: none; padding-left: 2.2em; margin: 0; font-size: .92em }
@media print { body { max-width: none; padding: 0 } }
'''


def files():
    """chapters in the order of the README, the examples follow chapter 16"""
    text = (ROOT / 'README.md').read_text(encoding='utf-8')
    result = []
    for number, name in re.findall(r'^(?:- )?(\w+)\. \[[^\]]*\]\(([\w-]+\.md)\)', text, re.M):
        result.append((number, name))
        if name.startswith('16'):
            names = re.findall(r'^\| \[[^\]]*\]\((examples/[\w-]+\.md)\)', (ROOT / name).read_text(encoding='utf-8'), re.M)
            result += [('%s.%d' % (number, i + 1), n) for i, n in enumerate(names)]
    return result


def anchor(name):
    return pathlib.PurePosixPath(name).stem


def main():
    args = sys.argv[1:]
    chrome = None
    if '--pdf' in args:
        i = args.index('--pdf')
        chrome = args[i + 1]
        del args[i:i + 2]
    title_text = 'CMPL 3 manual'
    if '--title' in args:
        i = args.index('--title')
        title_text = args[i + 1]
        del args[i:i + 2]
    if '--source' in args:
        global ROOT
        i = args.index('--source')
        ROOT = pathlib.Path(args[i + 1]).resolve()
        del args[i:i + 2]
    folder = pathlib.Path(args[0] if args else 'build')
    folder.mkdir(parents=True, exist_ok=True)

    chapters = files()
    known = {anchor(n) for _, n in chapters}
    body, toc, ids, links = [], [], set(known), []
    for number, name in chapters:
        key = anchor(name)
        text = (ROOT / name).read_text(encoding='utf-8')
        # attributes for check_examples.py are not shown
        text = re.sub(r'^```(\w+) [^\n]*$', r'```\1', text, flags=re.M)
        html = subprocess.run(['pandoc', '-f', 'gfm+tex_math_dollars', '-t', 'html5', '--mathml', '--no-highlight', '--wrap=none',
                               '--id-prefix', key + '--'], input=text, capture_output=True, text=True, check=True).stdout
        title = re.search(r'<h1[^>]*>(.*?)</h1>', html, re.S)[1]
        html = re.sub(r'<h1[^>]*>', '<h1 id="%s">%s ' % (key, number), html, count=1)

        def link(m):
            path, _, part = m[1].partition('#')
            if not path:        # pandoc has already added the prefix
                part = part.removeprefix(key + '--')
            target = anchor(path) if path else key
            if target not in known:
                print('unknown link in', name, m[1])
            links.append((name, target + ('--' + part if part else '')))
            return 'href="#%s"' % links[-1][1]

        html = re.sub(r'href="((?!https?:|mailto:|files/)[^"]*)"', link, html)
        html = re.sub(r'href="files/[^"]*"', '', html)

        def pre(m):
            lines = unescape(m[1]).split('\n')
            css = [c for c, on in (('wide', max(map(len, lines)) > 90), ('long', len(lines) > 45)) if on]
            return '<pre class="%s"><code>%s</code></pre>' % (' '.join(css), m[1])

        html = re.sub(r'<pre[^>]*><code[^>]*>(.*?)</code></pre>', pre, html, flags=re.S)
        ids |= set(re.findall(r'id="([^"]+)"', html))
        body.append(html)
        sections = re.findall(r'<h2 id="([^"]+)">(.*?)</h2>', html, re.S) if '.' not in number and name[0] not in 'b' else []
        toc.append('<li><a href="#%s">%s&ensp;%s</a>%s</li>' % (key, number, title, ''.join(
            ['<ul>'] + ['<li><a href="#%s">%s</a></li>' % s for s in sections] + ['</ul>'] if sections else [])))
    for name, target in links:
        if target not in ids:
            print('missing target in', name, target)

    page = '<!DOCTYPE html>\n<html lang="en"><head><meta charset="utf-8"><title>%s</title><style>%s</style></head><body>' \
           '<h1 class="title">%s</h1><p>Draft</p><h1>Contents</h1><ul class="toc">%s</ul>\n%s</body></html>\n' \
           % (title_text, STYLE, title_text, '\n'.join(toc), '\n'.join(body))
    html_file = (folder / (re.sub(r' \d+', '', title_text).lower().replace(' ', '-') + '.html')).resolve()
    html_file.write_text(page, encoding='utf-8')
    print(html_file)
    if chrome:
        pdf_file = html_file.with_suffix('.pdf')
        subprocess.run([chrome, '--headless', '--no-sandbox', '--no-pdf-header-footer', '--generate-pdf-document-outline',
                        '--print-to-pdf=%s' % pdf_file, html_file.as_uri()], check=True, capture_output=True)
        print(pdf_file)


if __name__ == '__main__':
    main()
