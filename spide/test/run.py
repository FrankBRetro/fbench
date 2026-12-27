"""TaskMan for SpriNTtoMac on the simulated Atari of the spasm project, with a made-up U:\\KERN: run.py SPASM TASKMAN.PRG [test...]"""
import glob, os, shutil, subprocess, sys, tempfile, unittest

SPASM, PRG = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
NAME = os.path.basename(PRG)
WORK = tempfile.mkdtemp(prefix='gem')
EMU = os.path.join(WORK, 'emu68')


class App(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.mkdtemp(dir=WORK)
        os.mkdir(os.path.join(self.d, 'CLIPBRD'))
        shutil.copy(PRG, os.path.join(self.d, NAME))

    def put(self, n, s):
        p = os.path.join(self.d, n)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'wb') as f:
            f.write(s if isinstance(s, bytes) else s.replace('\n', '\r\n').encode('latin-1'))

    def get(self, n, how='latin-1'):
        with open(os.path.join(self.d, n), 'rb') as f:
            s = f.read()
        return s.decode(how).replace('\r\n', '\n') if how else s

    def there(self, n):
        return os.path.exists(os.path.join(self.d, n))

    def run_(self, script, *args, multi=True, limit=9000, **env):
        self.put('../s', script)
        e = dict(os.environ, EMU_LONG='1', **{k: str(v) for k, v in env.items()})
        if multi:
            e.update(EMU_MULTI='1', EMU_MINT='1')
        r = subprocess.run([EMU, '-max', str(limit), '-gem', '../s', NAME, *args], cwd=self.d, env=e, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
        out = r.stdout.decode('latin-1')
        for p in glob.glob(os.path.join(self.d, '*.ppm')):
            if os.environ.get('SHOTS'):
                shutil.copy(p, os.path.join(os.environ['SHOTS'], self._testMethodName + '-' + os.path.basename(p)))
            os.remove(p)
        self.assertEqual(r.returncode, 0, out)
        self.assertNotIn('left open', out)
        return out

    MODES = {}, {'EMU_MONO': 1}, {'EMU_FONT': '8x8'}, {'EMU_FONT': '10x20'}


class Tests(App):
    def go(self, script, **env):                # EMU_LOOSE: a benchmark copies what it likes, and time goes by
        return self.run_(script, limit=60000, EMU_LOOSE=1, EMU_COLOURS=256, **env)

    def test_choose(self):                      # as in the other FBench: a click on a test, or on the bar of a group
        self.go('expect Line, 2 points\nexpect (39 of 39 selected)\nclicktext Dashed\nidle\nexpect (38 of 39\nclicktext VDI primitives\nidle\nexpect (39 of 39\nmenu Tests|Select AES\nidle\nexpect (0 of 39\nmessage 24 1\nidle\nmenu Tests|Select all\nidle\nkey Home\nkey ^Q\n')

    def test_run(self):                         # the results are out of the way while it measures, and come back; the report is that of the FBench above
        out = self.go('expect Line, 2 points\nmenu Tests|Select none\nclicktext Line, 2\nclicktext Dashed\nkey ^R\nidle 2\nexpect 591.0\nshot a.ppm\nkey ^E\nkey Esc\ntype R.TXT\nkey Return\nidle\nkey ^S\nkey Esc\ntype M.FBP\nkey Return\nidle\nmenu File|Results report\nkey Esc\ntype R.PDF\nkey Return\nidle\nkey ^Q\n')
        t = self.get('R.TXT'); self.assertIn('591.0', t); self.assertIn('Line, 2 points', t)
        self.assertIn('VDI.DASHLN', self.get('M.FBP')); self.assertTrue(self.get('R.PDF', None).startswith(b'%PDF'))

    def test_groups(self):                      # every kind of test, one of each sort at least, and on every screen
        for g in 'VDI', 'AES', 'alignment', 'full-screen', 'GDOS':
            with self.subTest(g):
                self.go('expect Line, 2 points\nmenu Tests|Select %s\nkey ^R\nidle 2\nabsent failed\nkey ^E\nkey Esc\ntype R.TXT\nkey Return\nidle\nkey ^Q\n' % g)
                self.assertIn('591.0', self.get('R.TXT'))
                self.assertNotIn('failed', self.get('R.TXT'))
        for env in self.MODES:
            self.run_('expect Line, 2 points\nshot b.ppm\nkey ^I\nidle\nexpect Operating system\nshot c.ppm\nkey ^Q\n', EMU_LOOSE=1, **env)

    def test_stop(self):                        # Escape
        self.go('expect Line, 2 points\nkey ^A\nduring key Esc\nidle\nexpect Baselines:1\nkey ^Q\n')

    def test_windows(self):                     # the results and the machine have windows of their own, and come back from the menu
        self.go('expect Line, 2 points\nkey ^U\nidle\nabsent Line, 2 points\nkey ^I\nidle\nexpect Operating system\nmenu Window|Results\nidle\nexpect Line, 2 points\nkey ^Q\n')

    def test_baseline(self):
        self.go('expect vs A: STE TOS\nmenu Tests|Select none\nclicktext Line, 2\nkey ^R\nidle 2\nkey ^S\nkey Esc\ntype M.FBP\nkey Return\nidle\nkey ^O\ntype M.FBP\nkey Return\nidle\nexpect vs B:\nexpect Baselines:2\nmenu Baseline|A:\nidle\nexpect vs A: STE TOS\nmenu Baseline|B:\nidle\nmenu Baseline|Clear\nidle\nexpect Baselines:1\nmenu File|Compare\ntype M.FBP\nkey Return\nexpect COMPARE.PDF\nkey Return\nkey ^Q\n')
        self.assertTrue(self.there('COMPARE.PDF'))

    def test_options(self):
        self.go('expect Time:1s\nmenu Options|Duration: 3\nidle\nexpect Time:3s\nmenu Options|Long run\nmenu Options|Machine\nidle\nshot d.ppm\ntype Falcon\nkey Return\nidle\nexpect - Falcon\nkey ^I\nidle\nexpect Falcon\nkey ^Q\n')
        self.go('expect Time:3s\nexpect - Falcon\nkey ^Q\n'); self.assertIn('ten=1', self.get('FBENCH.INF'))

    def test_port(self):                        # the commands of the other FBench
        self.go('expect Line, 2 points\nrexx 0 VERSION\nresult Fbench 1.4\nrexx 0 RUN VDI.PLINE2 AES.WGET\nresult =2\nrexx 0 SCORE VDI.PLINE2\nresult 591.0\nrexx 10 RUN NOTHING\nrexx 0 FLOW Letters\nrexx 0 FLOWSTART\nrexx 0 FLOWSTEP open\nrexx 0 FLOWSTOP\nrexx 0 FLOWVALUE cpu 12.5 %\nrexx 0 FLOWREPORT F.TXT\nrexx 0 FLOWREPORT F.PDF\nrexx 0 LABEL VDI.PLINE2 A short line\nidle\nexpect A short line\nrexx 0 GET bar\nrexx 0 QUIT\n', EMU_REXX=1)
        self.assertIn('Letters', self.get('F.TXT')); self.assertTrue(self.there('F.PDF'))


if __name__ == '__main__':
    subprocess.run(['cc', '-O2', '-w', '-o', EMU, *glob.glob(SPASM + '/tests/emu/*.c'), '-lm'], check=True)
    names = [a if '.' in a else 'Tests.' + a for a in sys.argv[3:]]
    del sys.argv[1:]
    try:
        r = unittest.TextTestRunner(verbosity=1).run(unittest.defaultTestLoader.loadTestsFromNames(names or ['Tests'], sys.modules['__main__']))
    finally:
        shutil.rmtree(WORK, True)
    sys.exit(not r.wasSuccessful())
