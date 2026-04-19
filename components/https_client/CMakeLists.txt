idf_component_register(
    SRCS "http.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_http_client esp_https_server esp-tls
    EMBED_TXTFILES server_root_cert.pem
)