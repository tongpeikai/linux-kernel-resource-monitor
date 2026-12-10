// SPDX-License-Identifier: GPL-2.0
#include "../include/kresmon.h"
#include <linux/swap.h>
int kresmon_memory_show(struct seq_file *m,void *v){struct sysinfo i,sw;si_meminfo(&i);si_swapinfo(&sw);seq_printf(m,"total_kb %lu\nfree_kb %lu\navailable_kb %lu\nbuffers_kb %lu\nfile_pages_kb %lu\nswap_total_kb %lu\nswap_free_kb %lu\n",i.totalram<<(PAGE_SHIFT-10),i.freeram<<(PAGE_SHIFT-10),si_mem_available()<<(PAGE_SHIFT-10),i.bufferram<<(PAGE_SHIFT-10),global_node_page_state(NR_FILE_PAGES)<<(PAGE_SHIFT-10),sw.totalswap<<(PAGE_SHIFT-10),sw.freeswap<<(PAGE_SHIFT-10));return 0;}
int memory_open(struct inode *i,struct file *f){return single_open(f,kresmon_memory_show,NULL);}
