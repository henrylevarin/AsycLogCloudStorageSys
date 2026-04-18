#pragma once
#define Debug(fmt,...) Debug(__FILE__,__LINE__,fmt,##__VA_ARGS__)
#define INFO(fmt,...) INFO(__FILE__,__LINE__,fmt,##__VA_ARGS__)
#define WARN(fmt,...) WARN(__FILE__,__LINE__,fmt,##__VA_ARGS__)
#define ERROR(fmt,...) ERROR(__FILE__,__LINE__,fmt,##__VA_ARGS__)
#define FATAL(fmt,...) FATAL(__FILE__,__LINE__,fmt,##__VA_ARGS__)