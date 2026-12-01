"""Run against a Unimal executable. All inputs and outputs use a temporary directory."""
from pathlib import Path
import subprocess
import sys
import tempfile

source = [
    '#MP Include "defs.inc"',
    '#MP For i=1, 2',
    'L#mp%di line=#mp%duAutoLine',
    '#MP Expand Stamp()',
    'R#mp%di line=#mp%duAutoLine',
    '#MP Endfor',
    'Z line=#mp%duAutoLine',
]
definitions = ['#MP Macro Stamp', 'M line=#mp%duAutoLine', '#MP Endm']
expected = ['L1 line=3', 'M line=2', 'R1 line=5',
            'L2 line=3', 'M line=2', 'R2 line=5', 'Z line=7']

def write_input(path, lines, newline, terminated):
    data = newline.join(line.encode('ascii') for line in lines)
    path.write_bytes(data + (newline if terminated else b''))

def main():
    exe = Path(sys.argv[1]).resolve(strict=True)
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        for newline in (b'\n', b'\r\n'):
            for main_terminated in (False, True):
                for include_terminated in (False, True):
                    write_input(root/'resume.u', source, newline, main_terminated)
                    write_input(root/'defs.inc', definitions, newline, include_terminated)
                    result = subprocess.run([str(exe), 'resume.u'], cwd=root,
                                            capture_output=True, timeout=15)
                    actual = result.stdout.replace(b'\r\n', b'\n')
                    if result.returncode or actual != ('\n'.join(expected)+'\n').encode('ascii'):
                        raise SystemExit(f'Failed for {newline!r}, main EOF newline={main_terminated}, '
                                         f'include EOF newline={include_terminated}: '
                                         f'{result.returncode}, {result.stdout!r}, {result.stderr!r}')
    print('All eight macro-return, include-return and loop-rewind cases passed.')

if __name__ == '__main__':
    main()
