switch (s[0]) {
    case 'e':
        switch (s[1]) {
            case 'n':
                switch (s[2]) {
                    case 'c':
                        switch (s[3]) {
                            case '\0': return 1;
                            default: return 0;
                        }
                    default: return 0;
                }
            default: return 0;
        }
    case 'd':
        ...
    default: return 0;
}