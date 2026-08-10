#ifndef SYSTEM_CONTROL_H
#define SYSTEM_CONTROL_H

void SystemControl_EnableFaultHandlers(void);
void SystemControl_Reset(void) __attribute__((noreturn));

#endif /* SYSTEM_CONTROL_H */
