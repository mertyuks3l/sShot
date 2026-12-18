/*
 * Wayland capture through the xdg-desktop-portal Screenshot interface.
 *
 * The portal writes the screenshot to a file and answers with its URI on
 * the org.freedesktop.portal.Request "Response" signal.
 */

#include "capture.h"

#include <stdio.h>
#include <string.h>

#include <gio/gio.h>
#include <SDL3_image/SDL_image.h>

#define PATH_BUFFER_SIZE 256

typedef struct {
    GMainLoop *loop;
    char path[PATH_BUFFER_SIZE];
} PortalRequest;

/* Copy a file:// URI into dest as a plain path, truncating if needed. */
static void uri_to_path(char *dest, size_t dest_size, const char *uri)
{
    const char *prefix = "file://";
    const size_t prefix_len = strlen(prefix);

    if (uri == NULL) {
        dest[0] = '\0';
        return;
    }
    if (strncmp(uri, prefix, prefix_len) == 0)
        uri += prefix_len;

    size_t len = strlen(uri);
    if (len >= dest_size)
        len = dest_size - 1;
    memcpy(dest, uri, len);
    dest[len] = '\0';
}

/* Runs when the portal has taken the screenshot (or failed). */
static void on_portal_response(GDBusConnection *conn, const gchar *sender,
                               const gchar *object_path, const gchar *interface,
                               const gchar *signal, GVariant *parameters,
                               gpointer user_data)
{
    (void)conn; (void)sender; (void)object_path; (void)interface; (void)signal;
    PortalRequest *req = user_data;
    guint32 response;
    GVariant *results;

    /* Signature (ua{sv}): response code (0 = success) and a results dict */
    g_variant_get(parameters, "(u@a{sv})", &response, &results);

    if (response == 0) {
        const gchar *uri;
        if (g_variant_lookup(results, "uri", "&s", &uri))
            uri_to_path(req->path, sizeof(req->path), uri);
    }

    g_variant_unref(results);
    g_main_loop_quit(req->loop);
}

static void request_screenshot(PortalRequest *req)
{
    GError *error = NULL;

    GDBusConnection *conn = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &error);
    req->loop = g_main_loop_new(NULL, FALSE);

    /* NULL object path: catch the Response of any request object */
    g_dbus_connection_signal_subscribe(conn, NULL,
                                       "org.freedesktop.portal.Request", "Response",
                                       NULL, NULL, G_DBUS_SIGNAL_FLAGS_NONE,
                                       on_portal_response, req, NULL);

    GVariant *result = g_dbus_connection_call_sync(
        conn, "org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.Screenshot", "Screenshot",
        g_variant_new("(s@a{sv})", "", g_variant_new_array(G_VARIANT_TYPE("{sv}"), NULL, 0)),
        G_VARIANT_TYPE("(o)"), G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);

    if (error) {
        fprintf(stderr, "Screenshot portal call failed: %s\n", error->message);
        return;
    }

    g_variant_unref(result);
    g_main_loop_run(req->loop);
    g_object_unref(conn);
}

SDL_Surface *capture_wayland(void)
{
    PortalRequest req = { 0 };

    request_screenshot(&req);
    if (req.path[0] == '\0')
        return NULL;

    SDL_Surface *surface = IMG_Load(req.path);
    if (surface == NULL)
        fprintf(stderr, "Error loading screenshot image: %s\n", SDL_GetError());
    return surface;
}
