// Auto-generated Dynamic Per-Benchmark YARA Rules (Self-Checked against ORIGINAL)
// String/Import rules test static string survival; Byte rules test machine-code structural survival.

rule Auto_algorithms_Str_Strict {
    meta:
        description = "Dynamic string/import Strict (AND) signature for algorithms"
        source = "algorithms"
        mode = "STRICT"
    strings:
        $s1 = "Fibonacci(10) = %d" ascii
        $s2 = "Prime numbers: " ascii
        $s3 = "Sorted array: " ascii
    condition:
        all of them
}

rule Auto_algorithms_Str_OR {
    meta:
        description = "Dynamic string/import OR signature for algorithms"
        source = "algorithms"
        mode = "OR_CRITIQUE"
    strings:
        $s1 = "Fibonacci(10) = %d" ascii
        $s2 = "Prime numbers: " ascii
        $s3 = "Sorted array: " ascii
        $s4 = "Max value: %d" ascii
        $s5 = "Reversed: %s" ascii
    condition:
        1 of them
}

rule Auto_algorithms_Byte_Strict {
    meta:
        description = "Dynamic .text opcode/byte Strict (AND) signature for algorithms"
        source = "algorithms"
        mode = "BYTE_STRICT"
    strings:
        $b1 = { 41 89 FE 41 55 41 54 55 53 48 83 EC 68 83 FF 01 } // fibonacci
        $b2 = { 00 00 00 41 56 41 55 41 54 55 53 48 8D 1D 6E 0F } // main
        $b3 = { 46 4C 8D 4F 04 0F 1F 00 83 FE 01 7E 3B 8D 56 FE } // bubble_sort
        $b4 = { 01 7E 45 8D 4E FE 48 8D 57 04 48 8D 74 8F 08 48 } // find_max
    condition:
        all of them
}

rule Auto_algorithms_Byte_OR {
    meta:
        description = "Dynamic .text opcode/byte OR signature for algorithms"
        source = "algorithms"
        mode = "BYTE_OR"
    strings:
        $b1 = { 41 89 FE 41 55 41 54 55 53 48 83 EC 68 83 FF 01 } // fibonacci
        $b2 = { 00 00 00 41 56 41 55 41 54 55 53 48 8D 1D 6E 0F } // main
        $b3 = { 46 4C 8D 4F 04 0F 1F 00 83 FE 01 7E 3B 8D 56 FE } // bubble_sort
        $b4 = { 01 7E 45 8D 4E FE 48 8D 57 04 48 8D 74 8F 08 48 } // find_max
    condition:
        1 of them
}

rule Auto_calcolatrice_Str_Strict {
    meta:
        description = "Dynamic string/import Strict (AND) signature for calcolatrice"
        source = "calcolatrice"
        mode = "STRICT"
    strings:
        $s1 = "Errore: divisione per zero!" ascii
        $s2 = "=== Calcolatrice ===" ascii
        $s3 = "Inserisci due numeri: " ascii
    condition:
        all of them
}

rule Auto_calcolatrice_Str_OR {
    meta:
        description = "Dynamic string/import OR signature for calcolatrice"
        source = "calcolatrice"
        mode = "OR_CRITIQUE"
    strings:
        $s1 = "Errore: divisione per zero!" ascii
        $s2 = "=== Calcolatrice ===" ascii
        $s3 = "Inserisci due numeri: " ascii
        $s4 = "%lf %lf" ascii
        $s5 = "Risultato: %.2lf" ascii
    condition:
        1 of them
}

rule Auto_calcolatrice_Byte_Strict {
    meta:
        description = "Dynamic .text opcode/byte Strict (AND) signature for calcolatrice"
        source = "calcolatrice"
        mode = "BYTE_STRICT"
    strings:
        $b1 = { 48 8D 35 32 0F 00 00 BF 02 00 00 00 64 48 8B 04 } // main
        $b2 = { 66 0F 2E CA 7A 02 74 08 F2 0F 5E C1 C3 0F 1F 00 } // dividi
    condition:
        all of them
}

rule Auto_calcolatrice_Byte_OR {
    meta:
        description = "Dynamic .text opcode/byte OR signature for calcolatrice"
        source = "calcolatrice"
        mode = "BYTE_OR"
    strings:
        $b1 = { 48 8D 35 32 0F 00 00 BF 02 00 00 00 64 48 8B 04 } // main
        $b2 = { 66 0F 2E CA 7A 02 74 08 F2 0F 5E C1 C3 0F 1F 00 } // dividi
    condition:
        1 of them
}

rule Auto_crypto_aes_Str_Strict {
    meta:
        description = "Dynamic string/import Strict (AND) signature for crypto_aes"
        source = "crypto_aes"
        mode = "STRICT"
    strings:
        $s1 = "EVP_EncryptUpdate" ascii
        $s2 = "EVP_sha256" ascii
        $s3 = "Errore generazione salt" ascii
    condition:
        all of them
}

rule Auto_crypto_aes_Str_OR {
    meta:
        description = "Dynamic string/import OR signature for crypto_aes"
        source = "crypto_aes"
        mode = "OR_CRITIQUE"
    strings:
        $s1 = "EVP_EncryptUpdate" ascii
        $s2 = "EVP_sha256" ascii
        $s3 = "Errore generazione salt" ascii
        $s4 = "Salted__" ascii
        $s5 = "Errore scrittura header" ascii
    condition:
        1 of them
}

rule Auto_crypto_aes_Byte_Strict {
    meta:
        description = "Dynamic .text opcode/byte Strict (AND) signature for crypto_aes"
        source = "crypto_aes"
        mode = "BYTE_STRICT"
    strings:
        $b1 = { 41 57 41 56 49 89 D6 41 55 41 54 53 48 89 F3 48 } // decrypt_file
        $b2 = { 41 57 41 56 41 55 41 54 53 48 89 F3 48 8D 35 19 } // encrypt_file
        $b3 = { 41 55 41 54 55 53 48 81 EC 28 0A 00 00 64 48 8B } // main
    condition:
        all of them
}

rule Auto_crypto_aes_Byte_OR {
    meta:
        description = "Dynamic .text opcode/byte OR signature for crypto_aes"
        source = "crypto_aes"
        mode = "BYTE_OR"
    strings:
        $b1 = { 41 57 41 56 49 89 D6 41 55 41 54 53 48 89 F3 48 } // decrypt_file
        $b2 = { 41 57 41 56 41 55 41 54 53 48 89 F3 48 8D 35 19 } // encrypt_file
        $b3 = { 41 55 41 54 55 53 48 81 EC 28 0A 00 00 64 48 8B } // main
    condition:
        1 of them
}

rule Auto_rest_api_Str_Strict {
    meta:
        description = "Dynamic string/import Strict (AND) signature for rest_api"
        source = "rest_api"
        mode = "STRICT"
    strings:
        $s1 = "MHD_start_daemon" ascii
        $s2 = "MHD_destroy_response" ascii
        $s3 = "Items:" ascii
    condition:
        all of them
}

rule Auto_rest_api_Str_OR {
    meta:
        description = "Dynamic string/import OR signature for rest_api"
        source = "rest_api"
        mode = "OR_CRITIQUE"
    strings:
        $s1 = "MHD_start_daemon" ascii
        $s2 = "MHD_destroy_response" ascii
        $s3 = "Items:" ascii
        $s4 = "ID: %d, Data: %s" ascii
        $s5 = "/items" ascii
    condition:
        1 of them
}

rule Auto_rest_api_Byte_Strict {
    meta:
        description = "Dynamic .text opcode/byte Strict (AND) signature for rest_api"
        source = "rest_api"
        mode = "BYTE_STRICT"
    strings:
        $b1 = { 41 55 41 54 55 53 48 81 EC 28 04 00 00 4C 8B BC } // request_handler
        $b2 = { 15 B7 08 00 00 41 55 49 89 F5 41 54 55 48 89 FD } // list_items_str
        $b3 = { 24 2B 00 00 31 D2 53 48 89 C8 48 83 EC 08 66 2E } // add_item
        $b4 = { 58 2E 00 00 48 8D 90 50 0A 00 00 0F 1F 44 00 00 } // main
    condition:
        all of them
}

rule Auto_rest_api_Byte_OR {
    meta:
        description = "Dynamic .text opcode/byte OR signature for rest_api"
        source = "rest_api"
        mode = "BYTE_OR"
    strings:
        $b1 = { 41 55 41 54 55 53 48 81 EC 28 04 00 00 4C 8B BC } // request_handler
        $b2 = { 15 B7 08 00 00 41 55 49 89 F5 41 54 55 48 89 FD } // list_items_str
        $b3 = { 24 2B 00 00 31 D2 53 48 89 C8 48 83 EC 08 66 2E } // add_item
        $b4 = { 58 2E 00 00 48 8D 90 50 0A 00 00 0F 1F 44 00 00 } // main
    condition:
        1 of them
}

rule Auto_simple_add_Str_Strict {
    meta:
        description = "Dynamic string/import Strict (AND) signature for simple_add"
        source = "simple_add"
        mode = "STRICT"
    strings:
        $s1 = "Result: %d" ascii
    condition:
        all of them
}

rule Auto_simple_add_Str_OR {
    meta:
        description = "Dynamic string/import OR signature for simple_add"
        source = "simple_add"
        mode = "OR_CRITIQUE"
    strings:
        $s1 = "Result: %d" ascii
    condition:
        1 of them
}

rule Auto_simple_add_Byte_Strict {
    meta:
        description = "Dynamic .text opcode/byte Strict (AND) signature for simple_add"
        source = "simple_add"
        mode = "BYTE_STRICT"
    strings:
        $b1 = { 48 83 EC 08 BA 0C 00 00 00 BF 02 00 00 00 31 C0 } // main
    condition:
        all of them
}

rule Auto_simple_add_Byte_OR {
    meta:
        description = "Dynamic .text opcode/byte OR signature for simple_add"
        source = "simple_add"
        mode = "BYTE_OR"
    strings:
        $b1 = { 48 83 EC 08 BA 0C 00 00 00 BF 02 00 00 00 31 C0 } // main
    condition:
        1 of them
}
