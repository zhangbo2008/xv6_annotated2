//
// assembler macros to create x86 segments
//        word 16位,byte 8位.

#define SEG_NULLASM                                             \
        .word 0, 0;                                             \
        .byte 0, 0, 0, 0                                         


/*
//段描述符, 表示一段内存. 段描述符是64位, 
// 
// 段描述符的核心结构（x86）
// 段描述符是一个8字节（64位）的数据结构，包含以下关键信息：

// 基地址（32位）：段在内存中的起始地址（类似指针的核心功能）
// 限长（20位）：段的大小（结合粒度位可表示1B-4GB）
// 访问权限：可读/可写/可执行、特权级别、段是否存在等
// 寻址模式：16位/32位模式、粒度（字节/4KB）等


x86 段描述符结构（64位）
x86 段描述符由以下字段组成（按字节顺序）：

字节位置	字段含义	位数
0-1	段限长（低16位）	16
2-3	段基地址（低16位）	16
4	段基地址（中间8位）	8
5	段类型+属性	8
6	段限长（高4位）+ 标志位	8
7	段基地址（高8位）	8

下面代码就是来计算这个段描述符.
.word (((lim) >> 12) & 0xffff), ((base) & 0xffff);       先来2个16位. lim先往右12位.  因为lim是byte,但是我们要byte/4096这个单位的数.

.byte (((base) >> 16) & 0xff), (0x90 | (type)),         \
                (0xC0 | (((lim) >> 28) & 0xf)), (((base) >> 24) & 0xff)
第一个数是基地址去掉低16位后取8位.  第二个数是段类型加上下面的属性, 也就是下面定义的3个宏  STA_X  STA_W   STA_R   


(((lim) >> 28) & 0xf)) 表示段限长（高4位）  标志位0xC0= 1100 0000, 第七位是1, 第六位是1. 


在计算机科学中，二进制位的编号通常采用从0开始计数的方式，这与日常生活中从1开始计数的习惯不同。最低位被称为"第0位"而非"第一位"，主要是出于计算便利性和数学一致性的考虑。
第7位：G=1（粒度4KB）
第6位：D/B=1（32位模式）
*/
// The 0xC0 means the limit is in 4096-byte units
// and (for executable segments) 32-bit mode.
#define SEG_ASM(type,base,lim)                                  \
        .word (((lim) >> 12) & 0xffff), ((base) & 0xffff);      \
        .byte (((base) >> 16) & 0xff), (0x90 | (type)),         \
                (0xC0 | (((lim) >> 28) & 0xf)), (((base) >> 24) & 0xff)

#define STA_X     0x8       // Executable segment
#define STA_W     0x2       // Writeable (non-executable segments)
#define STA_R     0x2       // Readable (executable segments)
