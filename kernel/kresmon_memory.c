// SPDX-License-Identifier: GPL-2.0
#include "../include/kresmon.h"
#include <linux/swap.h>

int kresmon_memory_show(struct seq_file *m, void *v)
{
	struct sysinfo info;

	si_meminfo(&info);
	seq_printf(m,
		   "total_kb %lu\nfree_kb %lu\navailable_kb %lu\n"
		   "buffers_kb %lu\nfile_pages_kb %lu\n"
		   "swap_total_kb 0\nswap_free_kb 0\n",
		   info.totalram << (PAGE_SHIFT - 10),
		   info.freeram << (PAGE_SHIFT - 10),
		   si_mem_available() << (PAGE_SHIFT - 10),
		   info.bufferram << (PAGE_SHIFT - 10),
		   global_node_page_state(NR_FILE_PAGES) << (PAGE_SHIFT - 10));
	return 0;
}
int memory_open(struct inode *i,struct file *f){return single_open(f,kresmon_memory_show,NULL);}
