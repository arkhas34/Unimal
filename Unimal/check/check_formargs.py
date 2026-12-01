"""Exercise numeric formal arguments and numeric -N options in an isolated directory."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
import sys

def run(exe, cwd, contents, options=()):
    (cwd / 'test.u').write_text(contents)
    return subprocess.run([str(exe), *options, 'test.u'], cwd=cwd,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=15)

def main():
    exe = Path(sys.argv[1]).resolve(strict=True)
    with TemporaryDirectory() as t:
        root = Path(t)
        body = ['#MP Macro Show']
        expected = []
        for arg in ['0', '00', '000', '1', '01', '001', '10', '010', '100']:
            body += ['#MP Set n = #' + arg + '#', 'n=#mp%dn']
            expected.append('n=' + str(int(arg) or 100))
        body += ['#MP Endm', '#MP Show(' + ','.join(map(str, range(1, 101))) + ')']
        result = run(exe, root, '\n'.join(body) + '\n')
        if result.returncode or result.stdout.decode().splitlines() != expected:
            raise SystemExit(f'Formal argument mismatch: {result.stdout!r}')
        result = run(exe, root, '#MP Macro Bad\n#MP Set n=#0001#\n#MP Endm\n#MP Bad(1)\n')
        if not result.returncode or b'L4000' not in result.stdout:
            raise SystemExit('A four-digit formal argument escaped the lexer diagnostic')
        longdir = root / ('long-path-' * 5)
        longdir.mkdir()
        for cwd in (root, longdir):
            for value in ('2007', '+2007', '-2007', '2147483647', '-2147483648',
                          ' 2007', '\t2007', '', '2147483648', '-2147483649'):
                valid = value in ('2007', '+2007', '-2007', '2147483647', '-2147483648')
                (cwd / 'option.txt').write_text('-Nbar=' + value + '\n')
                result = run(exe, cwd, 'bar=#mp%dbar\n', ['-foption.txt'])
                if valid:
                    if result.returncode or result.stdout.decode().splitlines() != ['bar=' + str(int(value))]:
                        raise SystemExit(f'Valid -N failed: {value!r}, {result.stdout!r}')
                elif not result.returncode or b'F0111' not in result.stdout:
                    raise SystemExit(f'Expected option diagnostic for {value!r}')
    print('Numeric formal arguments and -N option checks passed.')

if __name__ == '__main__':
    main()
