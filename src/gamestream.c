// Keep the patched client and these two operations in the same translation
// unit. They must use exactly its authenticated transport and client ID.
#include "../build/vendor/libgamestream/client.c"

static int request_data(PSERVER_DATA server, int app, PHTTP_DATA data) {
    if (!known_host || !server->paired || !data)
        return GS_FAILED;
    uuid_t id;
    char nonce[37], url[512], path[96] = "serverinfo?";
    uuid_generate_random(id);
    uuid_unparse(id, nonce);
    if (app > 0)
        snprintf(path, sizeof(path), "appasset?appid=%d&AssetType=2&AssetIdx=0&", app);
    snprintf(url, sizeof(url), "https://%s:%u/%suniqueid=%s&uuid=%s", server->serverInfo.address,
             server->httpsPort, path, unique_id, nonce);
    return http_request(url, data);
}

int rgds_asset(PSERVER_DATA server, int app, PHTTP_DATA data) {
    return app > 0 ? request_data(server, app, data) : GS_FAILED;
}

// Check what is running immediately before Resume or Quit. A stale library
// must never turn a command for one application into a command for another.
int rgds_parse_status(PHTTP_DATA data) {
    int result = -1;
    char *game = NULL, *state = NULL, *paired = NULL;
    if (xml_status(data->memory, data->size) == GS_OK &&
        xml_search(data->memory, data->size, "PairStatus", &paired) == GS_OK && paired &&
        strcmp(paired, "1") == 0 && xml_search(data->memory, data->size, "state", &state) == GS_OK && state &&
        xml_search(data->memory, data->size, "currentgame", &game) == GS_OK && game) {
        if (strstr(state, "_SERVER_BUSY")) {
            char *end = NULL;
            long id = strtol(game, &end, 10);
            if (id > 0 && id <= INT_MAX && !*end)
                result = (int)id;
        } else if (strstr(state, "_SERVER_FREE"))
            result = 0;
    } else if (paired && !strcmp(paired, "0")) {
        result = -2;
    }
    free(paired);
    free(state);
    free(game);
    return result;
}
int rgds_current(PSERVER_DATA server) {
    PHTTP_DATA data = http_create_data();
    if (!data)
        return -1;
    int result = request_data(server, 0, data) == GS_OK ? rgds_parse_status(data) : -1;
    http_free_data(data);
    return result;
}

// Probe a proposed address using the original public key. The new address
// never gets a trust file unless a pinned, paired server answers successfully.
int rgds_verify_move(char *candidate, const char *existing_pin) {
    SERVER_DATA probe = {0};
    if (load_unique_id("data") != GS_OK || load_cert("data") || http_init("data", 0) != GS_OK ||
        http_pin(existing_pin) != GS_OK)
        return 0;
    LiInitializeServerInformation(&probe.serverInfo);
    probe.serverInfo.address = candidate;
    probe.httpsPort = 47984;
    known_host = true;
    probe.paired = true;
    return rgds_current(&probe) >= 0;
}
