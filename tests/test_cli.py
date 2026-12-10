import importlib.util, pathlib, tempfile, unittest
from unittest.mock import mock_open, patch
spec=importlib.util.spec_from_file_location('cli', pathlib.Path(__file__).parents[1]/'userspace'/'kresmon_cli.py')
cli=importlib.util.module_from_spec(spec); spec.loader.exec_module(cli)
class CliTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory(); base=pathlib.Path(self.tmp.name); cli.BASE=base
        (base/'processes').write_text('pid tgid ppid state threads vm_kb rss_kb cpu_ns start_ns comm\n10 10 1 S 1 100 50 200 1 worker\n')
        (base/'memory').write_text('total_kb 1000\nfree_kb 400\n')
        (base/'events').write_text('sequence timestamp_ns type pid ppid comm\n1 2 FORK 10 1 worker\n')
    def tearDown(self): self.tmp.cleanup()
    def test_process_parser(self): self.assertEqual(cli.ints(cli.rows('processes'))[0]['rss_kb'],50)
    def test_memory_parser(self): self.assertEqual(cli.memory()['free_kb'],'400')
    def test_memory_merges_swap_from_meminfo(self):
        data='SwapTotal:       2048 kB\nSwapFree:         1536 kB\n'
        with patch('pathlib.Path.read_text', mock_open(read_data=data)):
            self.assertEqual(cli.memory()['swap_total_kb'], '2048')
            self.assertEqual(cli.memory()['swap_free_kb'], '1536')
    def test_event_filter_fields(self): self.assertEqual(cli.rows('events')[0]['type'],'FORK')
    def test_findings_threshold(self): self.assertEqual(cli.findings([{'pid':1,'rss_kb':300}],200)[0]['reason'],'high RSS')
    def test_cpu_delta_and_pid_reuse(self):
        old={'pid':1,'start_ns':10,'cpu_ns':100}; new={'pid':1,'start_ns':10,'cpu_ns':300}
        self.assertEqual(cli.cpu_percent(old,new,200),100.0)
        self.assertIsNone(cli.cpu_percent(old,dict(new,start_ns=11),200))
    def test_rss_growth(self):
        old={'pid':1,'start_ns':10,'rss_kb':100}; new={'pid':1,'start_ns':10,'rss_kb':300}
        self.assertEqual(cli.rss_growth(old,new,2_000_000_000)['delta_kb'],200)
    def test_sample_enrichment_negative_growth(self):
        old=[{'pid':1,'start_ns':10,'cpu_ns':100,'rss_kb':300}]
        new=[{'pid':1,'start_ns':10,'cpu_ns':300,'rss_kb':100}]
        row=cli.enrich_samples(old,new,200)[0]
        self.assertEqual(row['cpu_percent'],100.0)
        self.assertEqual(row['rss_delta_kb'],-200)
    def test_sample_enrichment_exit_and_bad_interval(self):
        self.assertEqual(cli.enrich_samples([{'pid':1,'start_ns':10,'cpu_ns':1,'rss_kb':1}],[],100),[])
        row=cli.enrich_samples([{'pid':1,'start_ns':10,'cpu_ns':1,'rss_kb':1}], [{'pid':1,'start_ns':10,'cpu_ns':2,'rss_kb':2}],0)[0]
        self.assertIsNone(row['cpu_percent'])
if __name__=='__main__': unittest.main()
