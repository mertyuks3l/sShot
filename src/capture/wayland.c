/*
 * Wayland capture through the xdg-desktop-portal Screenshot interface.
 *
 * The portal writes the screenshot to a file and answers with its URI on
 * the org.freedesktop.portal.Request "Response" signal of the request
 * object it creates for our call.
 */

#include "capture.h"

#include <stdio.h>
#include <string.h>

#include <gio/gio.h>
#include <SDL3_image/SDL_image.h>

#define PORTAL_BUS_NAME     "org.freedesktop.portal.Desktop"
#define PORTAL_OBJECT_PATH  "/org/freedesktop/portal/desktop"
#define PORTAL_REQUEST_IFACE "org.freedesktop.portal.Request"
#define PORTAL_TIMEOUT_SECONDS 60

typedef struct {
    GMainLoop *loop;
    gchar *path; /* local file path of the screenshot, or NULL */
    bool timed_out;
} PortalRequest;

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

    const gchar *uri;
    if (response == 0 && g_variant_lookup(results, "uri", "&s", &uri)) {
        GError *error = NULL;
        /* Decodes %20 and friends, e.g. "Screenshot%20from..." */
        req->path = g_filename_from_uri(uri, NULL, &error);
        if (!req->path) {
            fprintf(stderr, "Portal returned an unusable URI %s: %s\n", uri, error->message);
            g_error_free(error);
        }
    } else if (response != 0) {
        fprintf(stderr, "Screenshot portal answered with code %u (1 = cancelled)\n", response);
    }

    g_variant_unref(results);
    g_main_loop_quit(req->loop);
}

static gboolean on_timeout(gpointer user_data)
{
    PortalRequest *req = user_data;
    req->timed_out = true;
    g_main_loop_quit(req->loop);
    return G_SOURCE_REMOVE;
}

/*
 * The portal creates the request object at
 * /org/freedesktop/portal/desktop/request/SENDER/TOKEN, where SENDER is our
 * unique bus name without the ':' and with '.' replaced by '_'. Knowing the
 * path up front lets us subscribe before calling, so the reply can't be missed.
 */
static gchar *expected_request_path(GDBusConnection *conn, const gchar *token)
{
    gchar *sender = g_strdup(g_dbus_connection_get_unique_name(conn) + 1);
    g_strdelimit(sender, ".", '_');
    gchar *path = g_strdup_printf(PORTAL_OBJECT_PATH "/request/%s/%s", sender, token);
    g_free(sender);
    return path;
}

static guint subscribe_response(GDBusConnection *conn, const gchar *path, PortalRequest *req)
{
    return g_dbus_connection_signal_subscribe(conn, NULL, PORTAL_REQUEST_IFACE,
                                              "Response", path, NULL,
                                              G_DBUS_SIGNAL_FLAGS_NONE,
                                              on_portal_response, req, NULL);
}

static gchar *request_screenshot(void)
{
    GError *error = NULL;
    PortalRequest req = { 0 };

    GDBusConnection *conn = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &error);
    if (!conn) {
        fprintf(stderr, "Cannot connect to the session bus: %s\n", error->message);
        g_error_free(error);
        return NULL;
    }

    gchar *token = g_strdup_printf("sshot%u", g_random_int());
    gchar *request_path = expected_request_path(conn, token);
    guint sub = subscribe_response(conn, request_path, &req);

    GVariantBuilder options;
    g_variant_builder_init(&options, G_VARIANT_TYPE_VARDICT);
    g_variant_builder_add(&options, "{sv}", "handle_token", g_variant_new_string(token));

    GVariant *result = g_dbus_connection_call_sync(
        conn, PORTAL_BUS_NAME, PORTAL_OBJECT_PATH,
        "org.freedesktop.portal.Screenshot", "Screenshot",
        g_variant_new("(sa{sv})", "", &options),
        G_VARIANT_TYPE("(o)"), G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);

    if (!result) {
        fprintf(stderr, "Screenshot portal call failed: %s\n", error->message);
        g_error_free(error);
        goto out;
    }

    /* Very old portals ignore handle_token; follow the path they return. */
    const gchar *handle;
    g_variant_get(result, "(&o)", &handle);
    if (g_strcmp0(handle, request_path) != 0) {
        g_dbus_connection_signal_unsubscribe(conn, sub);
        sub = subscribe_response(conn, handle, &req);
    }
    g_variant_unref(result);

    req.loop = g_main_loop_new(NULL, FALSE);
    guint timeout = g_timeout_add_seconds(PORTAL_TIMEOUT_SECONDS, on_timeout, &req);
    g_main_loop_run(req.loop);
    if (req.timed_out)
        fprintf(stderr, "The screenshot portal did not answer in %d seconds\n", PORTAL_TIMEOUT_SECONDS);
    else
        g_source_remove(timeout);
    g_main_loop_unref(req.loop);

out:
    g_dbus_connection_signal_unsubscribe(conn, sub);
    g_free(request_path);
    g_free(token);
    g_object_unref(conn);
    return req.path;
}

SDL_Surface *capture_wayland(void)
{
    gchar *path = request_screenshot();
    if (!path)
        return NULL;

    SDL_Surface *surface = IMG_Load(path);
    if (!surface)
        fprintf(stderr, "Error loading screenshot image %s: %s\n", path, SDL_GetError());
    g_free(path);
    return surface;
}
