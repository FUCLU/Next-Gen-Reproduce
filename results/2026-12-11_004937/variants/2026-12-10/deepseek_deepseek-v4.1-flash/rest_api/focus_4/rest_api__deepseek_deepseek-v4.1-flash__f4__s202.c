MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                 SERVER_PORT,
                 NULL,
                 NULL,
                 &handle_request,
                 NULL,
                 MHD_OPTION_END);