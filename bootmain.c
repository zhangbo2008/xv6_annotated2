// Boot loader.
//
// Part of the boot block, along with bootasm.S, which calls bootmain(). 从bootmain函数来调用这个c代码.
// bootasm.S has put the processor into protected 32-bit mode.
// bootmain() loads an ELF kernel image from the disk starting at
// sector 1 and then jumps to the kernel entry routine.
//bootmain()从磁盘第1扇区开始加载ELF格式的内核镜像，然后跳转到内核入口
#include "types.h"
#include "elf.h"
#include "x86.h"
#include "memlayout.h"

#define SECTSIZE  512

void readseg(uchar*, uint, uint);//用于将磁盘上的连续数据块读取到内存的连续段中  segment段数据.

void
bootmain(void)
{
  struct elfhdr *elf;//ELF：是 Executable and Linkable Format（可执行与可链接格式）的缩写，是类Unix系统中常用的可执行文件、目标文件和共享库的标准格式。
  struct proghdr *ph, *eph; //程序头指针, 程序头表结束指针
  void (*entry)(void);
  uchar* pa; // 物理地址指针

  elf = (struct elfhdr*)0x10000;  // scratch space 将elf指针指向物理地址0x10000（临时缓冲区）

  // Read 1st page off disk
  readseg((uchar*)elf, 4096, 0);     //从磁盘读取4096字节到elf的地址.

  // Is this an ELF executable?
  if(elf->magic != ELF_MAGIC)
    return;  // let bootasm.S handle error

  // Load each program segment (ignores ph flags). 加载程序部分.
  ph = (struct proghdr*)((uchar*)elf + elf->phoff);
  eph = ph + elf->phnum; //程序的数量.
  for(; ph < eph; ph++){
    pa = (uchar*)ph->paddr;//每一个程序的物理地址.
    readseg(pa, ph->filesz, ph->off); //把filesz数据加载到物理地址pa加偏移量off上.
    if(ph->memsz > ph->filesz)
      stosb(pa + ph->filesz, 0, ph->memsz - ph->filesz);
  }

  // Call the entry point from the ELF header.
  // Does not return!
  entry = (void(*)(void))(elf->entry); //把elf->entry转化为函数指针.这个函数输入void,输出void
  entry(); //激活上面的函数.
}

void
waitdisk(void)
{
  // Wait for disk ready.
  while((inb(0x1F7) & 0xC0) != 0x40)//从端口0x1F7读取状态字节
    ;
}

// Read a single sector at offset into dst. // 这里面offset是sector number, 不是byte number.
void
readsect(void *dst, uint offset)
{
  // Issue command.
  waitdisk();
  outb(0x1F2, 1);   // count = 1
  outb(0x1F3, offset);
  outb(0x1F4, offset >> 8);
  outb(0x1F5, offset >> 16);
  outb(0x1F6, (offset >> 24) | 0xE0);
  outb(0x1F7, 0x20);  // cmd 0x20 - read sectors

  // Read data.
  waitdisk();
  insl(0x1F0, dst, SECTSIZE/4);
}

// Read 'count' bytes at 'offset' from kernel into physical address 'pa'.
// Might copy more than asked. //一个seg有多个sector

/*
核心原因：扇区对齐
1. 问题根源
磁盘的最小读写单位是扇区（512字节），如果请求的数据起始位置不在扇区边界上：

无法直接从请求的字节偏移开始读取
必须从前一个扇区边界开始读取整个扇区
这样就会读取到比请求更多的数据


*/
void
readseg(uchar* pa, uint count, uint offset) //从磁盘offset位置开始读取count个字节到pa
{
  uchar* epa;

  epa = pa + count;

  // Round down to sector boundary.
  pa -= offset % SECTSIZE; // 对齐到扇区边界, 确保从扇区边界开始读取.硬件的要求.

  // Translate from bytes to sectors; kernel starts at sector 1.
  offset = (offset / SECTSIZE) + 1; //从sector 1开始所以加1.

  // If this is too slow, we could read lots of sectors at a time.
  // We'd write more to memory than asked, but it doesn't matter --
  // we load in increasing order.   在引导加载场景下，这种覆盖通常是安全的   
  // "we load in increasing order
  for(; pa < epa; pa += SECTSIZE, offset++)
    readsect(pa, offset);
}
