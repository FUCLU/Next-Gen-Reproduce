struct MHD_Daemon *MHD_start_daemon(unsigned int flags,
                                    unsigned short port,
                                    MHD_AccessHandlerCallback apc,
                                    void *apc_cls,
                                    ...);