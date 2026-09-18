# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'

# 1. FreeRTOSConfig.h：heap 51200
p = root + r'\Core\Inc\FreeRTOSConfig.h'
t = io.open(p, encoding='utf-8', errors='replace').read()
if '((size_t)20480)' in t:
    t = t.replace('#define configTOTAL_HEAP_SIZE                    ((size_t)20480)',
                  '#define configTOTAL_HEAP_SIZE                    ((size_t)51200)', 1)
    io.open(p, 'w', encoding='utf-8', newline='\n').write(t)
    print('FreeRTOSConfig.h: heap -> 51200')
# configASSERT 确保关闭
if '((void)0)' not in t:
    t = io.open(p, encoding='utf-8', errors='replace').read()
    for i, l in enumerate(t.splitlines(), start=1):
        if 'configASSERT' in l and 'define' in l and 'void' not in l:
            print(f'configASSERT L{i}: {l.strip()}')
            break

# 2. port.c 加调度器启动链路调试打印
p = root + r'\Middlewares\Third_Party\FreeRTOS\Source\portable\RVDS\ARM_CM4F\port.c'
raw = open(p, 'rb').read()
try: t = raw.decode('utf-8')
except: t = raw.decode('gbk', errors='replace')

# 备份
bak = p + '.bak'
if not __import__('os').path.exists(bak):
    open(bak, 'wb').write(raw)
    print('port.c 备份完成')

# 2a. xPortStartScheduler 开头加打印
old = '''BaseType_t xPortStartScheduler( void )
{
	/* configMAX_SYSCALL_INTERRUPT_PRIORITY must not be set to 0.'''
new = '''BaseType_t xPortStartScheduler( void )
{
	extern void debug_printf(const char *fmt, ...);
	debug_printf("[DBG] XPS enter");
	/* configMAX_SYSCALL_INTERRUPT_PRIORITY must not be set to 0.'''
if '[DBG] XPS enter' not in t:
    assert old in t, 'xPortStartScheduler anchor not found'
    t = t.replace(old, new, 1)
    print('port.c: XPS enter log')

# 2b. prvStartFirstTask 调用前加打印
old = '''	/* Start the first task. */
	prvStartFirstTask();'''
new = '''	/* Start the first task. */
	debug_printf("[DBG] start first task");
	prvStartFirstTask();'''
if '[DBG] start first task' not in t:
    assert old in t, 'prvStartFirstTask anchor not found'
    t = t.replace(old, new, 1)
    print('port.c: start first task log')

# 2c. vPortSVCHandler 汇编入口加 bl 调用
old = '''__asm void vPortSVCHandler( void )
{
	PRESERVE8

	/* Get the location of the current TCB. */'''
new = '''void vPortSVCHandler_DBG(void);
__asm void vPortSVCHandler( void )
{
	PRESERVE8

	bl vPortSVCHandler_DBG
	/* Get the location of the current TCB. */'''
if 'vPortSVCHandler_DBG' not in t:
    assert old in t, 'vPortSVCHandler anchor not found'
    t = t.replace(old, new, 1)
    print('port.c: SVC handler bl added')

# 2d. vPortSVCHandler_DBG 实现（放在 vPortSVCHandler 后）
old = '''/*-----------------------------------------------------------*/

__asm void prvStartFirstTask( void )'''
new = '''void vPortSVCHandler_DBG(void)
{
	extern void debug_printf(const char *fmt, ...);
	debug_printf("[DBG] SVC reached");
}
/*-----------------------------------------------------------*/

__asm void prvStartFirstTask( void )'''
if 'SVC reached' not in t:
    assert old in t, 'vPortSVCHandler_DBG insert anchor not found'
    t = t.replace(old, new, 1)
    print('port.c: vPortSVCHandler_DBG impl')

open(p, 'wb').write(t.encode('utf-8'))
print('done')
