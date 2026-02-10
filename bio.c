// Buffer cache.     磁盘缓冲是一个双向链表. 他用来降低磁盘访问次数.  不用单向链表. 双向链表前后查询速度更快.   bio.c这么命名我认为是buffer io的意思.
//
// The buffer cache is a linked list of buf structures holding
// cached copies of disk block contents.  Caching disk blocks
// in memory reduces the number of disk reads and also provides
// a synchronization point for disk blocks used by multiple processes.
//
// Interface:
// * To get a buffer for a particular disk block, call bread.
// * After changing buffer data, call bwrite to write it to disk.
// * When done with the buffer, call brelse.
// * Do not use the buffer after calling brelse.
// * Only one process at a time can use a buffer,
//     so do not keep them longer than necessary.
//
// The implementation uses two state flags internally:
// * B_VALID: the buffer data has been read from the disk.
// * B_DIRTY: the buffer data has been modified
//     and needs to be written to disk.

#include "types.h"
#include "defs.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "buf.h"

struct
{
  struct spinlock lock; // 保护缓冲区缓存的自旋锁
  struct buf buf[NBUF]; // buf元素组成的数组,这里面名字也起名叫buf,buf底层用链表来连接这NBUF个buf.

  // Linked list of all buffers, through prev/next.
  // head.next is most recently used.
  struct buf head;
} bcache; // 定义了一个匿名结构体, 然后新建了这个结构体的一个对象 bcache.

void binit(void)
{
  struct buf *b;

  initlock(&bcache.lock, "bcache");

  // PAGEBREAK!
  //  Create linked list of buffers
  bcache.head.prev = &bcache.head; // 头结点先把pre, next都指向自己
  bcache.head.next = &bcache.head;
  for (b = bcache.buf; b < bcache.buf + NBUF; b++)
  {                             // 遍历数组
    b->next = bcache.head.next; // 头部插入. 所以链表最后跟数组的顺序是相反的.
    b->prev = &bcache.head;     // 当前的前节点指向head
    initsleeplock(&b->lock, "buffer");
    bcache.head.next->prev = b;
    bcache.head.next = b;
  }
}

// Look through buffer cache for block on device dev.
// If not found, allocate a buffer.
// In either case, return locked buffer.
static struct buf *
bget(uint dev, uint blockno) // dev是设备号, blockno是块号
{
  struct buf *b;

  acquire(&bcache.lock);

  // Is the block already cached?  //先遍历缓存.
  for (b = bcache.head.next; b != &bcache.head; b = b->next)
  {
    if (b->dev == dev && b->blockno == blockno)
    {
      b->refcnt++; // 因为执行到这里, 就表示我们找到这个块了,所以下面一定要用. 所以引用计数先加一.
      release(&bcache.lock);
      acquiresleep(&b->lock);
      return b;
    }
  }

  // Not cached; recycle an unused buffer.
  // Even if refcnt==0, B_DIRTY indicates a buffer is in use
  // because log.c has modified it but not yet committed it.
  for (b = bcache.head.prev; b != &bcache.head; b = b->prev)
  { // 从后往前找,最老的cache先给他占用掉,因为LRU原则.
    if (b->refcnt == 0 && (b->flags & B_DIRTY) == 0)
    { // 如果引用计数为0,并且不脏,说明这个块已经写入磁盘了, 清空这个块不会丢数据. dirty的意思在计算机里面就是这个块还没跟磁盘同步.
      b->dev = dev;
      b->blockno = blockno;
      b->flags = 0;  // 表示设置为初始状态.
      b->refcnt = 1; // 利用这个cache
      release(&bcache.lock);
      acquiresleep(&b->lock);
      return b;
    }
  }
  panic("bget: no buffers");
}

// Return a locked buf with the contents of the indicated block.
struct buf *
bread(uint dev, uint blockno)
{
  struct buf *b;

  b = bget(dev, blockno);
  if ((b->flags & B_VALID) == 0)
  { // 这个地方表示先进行同步.flag跟valid不匹配,表示这个块还是脏的, 需要先同步.
    iderw(b);
  }
  return b;
}

// Write b's contents to disk.  Must be locked.
void bwrite(struct buf *b)
{
  if (!holdingsleep(&b->lock))
    panic("bwrite");
  b->flags |= B_DIRTY; // 强制flags设置为dirty
  iderw(b);            // 进行同步.
}

// Release a locked buffer.
// Move to the head of the MRU list.
void brelse(struct buf *b)
{
  if (!holdingsleep(&b->lock))
    panic("brelse");

  releasesleep(&b->lock);

  acquire(&bcache.lock);
  b->refcnt--;
  if (b->refcnt == 0)
  {
    // no one is waiting for it.
    b->next->prev = b->prev; // 双链表删除非常块,所以别用单链表.
    b->prev->next = b->next;

    b->next = bcache.head.next; // 然后把b再插入到链表的头部.这样链表还是维持总数不变.这块内存还能用来存别的, 从新放到头结点, 那么分配时候会优先使用这个.所以这种指针的设计可以让cache的利用率提高.
    b->prev = &bcache.head;     // 因为head不是指针, 所以加一个&
    bcache.head.next->prev = b;
    bcache.head.next = b;
  }

  release(&bcache.lock);
}
// PAGEBREAK!
//  Blank page.
