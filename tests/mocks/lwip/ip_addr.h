#pragma once
struct ip_addr_t { unsigned value=0; };
inline int ipaddr_aton(const char *,ip_addr_t *addr){addr->value=1;return 1;}
