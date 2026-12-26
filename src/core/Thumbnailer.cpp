#include "core/Thumbnailer.hpp"

#include <gst/gst.h>
#include <gdkmm/pixbuf.h>

#include <algorithm>
#include <mutex>

namespace mediateca::core {

namespace {

std::once_flag gstInitFlag;

} // namespace

void Thumbnailer::init()
{
    std::call_once(gstInitFlag, []() {
        gst_init(nullptr, nullptr);
    });
}

std::optional<Glib::RefPtr<Gdk::Pixbuf>>
Thumbnailer::generate(const std::filesystem::path& videoPath, int size)
{
    init();

    if (!std::filesystem::exists(videoPath)) {
        return std::nullopt;
    }

    GstElement* playbin = gst_element_factory_make("playbin", "playbin");
    if (!playbin) {
        return std::nullopt;
    }

    GstElement* sink = gst_element_factory_make("gdkpixbufsink", "sink");
    if (!sink) {
        gst_object_unref(playbin);
        return std::nullopt;
    }

    GstElement* audioSink = gst_element_factory_make("fakesink", "fakesink");
    g_object_set(G_OBJECT(playbin), "video-sink", sink, "audio-sink", audioSink, nullptr);

    const std::string uri = "file://" + videoPath.string();
    g_object_set(G_OBJECT(playbin), "uri", uri.c_str(), nullptr);

    gst_element_set_state(playbin, GST_STATE_PAUSED);

    GstBus* bus = gst_element_get_bus(playbin);
    GstMessage* msg = gst_bus_timed_pop_filtered(
        bus, 5 * GST_SECOND,
        static_cast<GstMessageType>(GST_MESSAGE_ERROR | GST_MESSAGE_ASYNC_DONE));

    bool ok = false;
    if (msg) {
        ok = (GST_MESSAGE_TYPE(msg) != GST_MESSAGE_ERROR);
        gst_message_unref(msg);
    }
    gst_object_unref(bus);

    std::optional<Glib::RefPtr<Gdk::Pixbuf>> result;

    if (ok) {
        gst_element_seek_simple(
            playbin, GST_FORMAT_TIME,
            static_cast<GstSeekFlags>(GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_KEY_UNIT),
            GST_SECOND);

        GstBus* seekBus = gst_element_get_bus(playbin);
        GstMessage* seekMsg = gst_bus_timed_pop_filtered(
            seekBus, 5 * GST_SECOND,
            static_cast<GstMessageType>(GST_MESSAGE_ASYNC_DONE | GST_MESSAGE_ERROR));
        if (seekMsg) {
            gst_message_unref(seekMsg);
        }
        gst_object_unref(seekBus);

        GdkPixbuf* pixbuf = nullptr;
        g_object_get(G_OBJECT(sink), "last-pixbuf", &pixbuf, nullptr);
        if (pixbuf) {
            auto ref = Glib::wrap(pixbuf, true);
            if (ref) {
                const int w = ref->get_width();
                const int h = ref->get_height();
                double scale = std::min(static_cast<double>(size) / w,
                                        static_cast<double>(size) / h);
                scale = std::min(scale, 1.0);
                if (scale < 1.0) {
                    try {
                        result = ref->scale_simple(
                            static_cast<int>(w * scale),
                            static_cast<int>(h * scale),
                            Gdk::INTERP_BILINEAR);
                    } catch (const Glib::Error&) {
                        result = ref;
                    }
                } else {
                    result = ref;
                }
            }
        }
    }

    gst_element_set_state(playbin, GST_STATE_NULL);
    gst_object_unref(playbin);

    return result;
}

} // namespace mediateca::core