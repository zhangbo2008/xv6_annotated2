struct buf {
  int flags;
  uint dev; //设备号
  uint blockno; // 块号
  struct sleeplock lock;
  uint refcnt;  //引用计数. 用来记录有多少个进程在使用这个缓冲区.
  struct buf *prev; // LRU cache list  //这里能看出来是一个双向链表.
  struct buf *next;
  struct buf *qnext; // disk queue
  uchar data[BSIZE];
};
#define B_VALID 0x2  // buffer has been read from disk
#define B_DIRTY 0x4  // buffer needs to be written to disk

