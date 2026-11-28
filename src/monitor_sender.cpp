#include <charconv>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <map>
#include <string>
#include <string_view>

#include <gst/gst.h>
#include <gst/gstdebugutils.h>

namespace {

struct Options {
    std::string pattern;
    int width = 0;
    int height = 0;
    int fps = 0;
    int port = 0;
    std::string output;
    int duration = 0;
    bool headless = false;
    std::string overlay_position = "top-center";
};

void print_usage(std::ostream& output) {
    output << "Usage: monitor_sender"
           << " --pattern <smpte|ball|snow|zone-plate>"
           << " --width <640|800|960>"
           << " --height <360|450|540>"
           << " --fps <5|10|15>"
           << " --port <5000-5999>"
           << " --output <recording.ts>"
           << " --duration <seconds>"
           << " [--overlay-position <top-left|top-center|bottom-right>]"
           << " [--headless]\n"
           << "\n"
           << "Options:\n"
           << "  --pattern   Video test pattern\n"
           << "  --width     Video width in pixels\n"
           << "  --height    Video height in pixels\n"
           << "  --fps       Video frame rate\n"
           << "  --port      RTP/UDP destination port\n"
           << "  --output    MPEG-TS recording path (.ts)\n"
           << "  --duration  Run duration in seconds\n"
           << "  --overlay-position  Position of the team and video information\n"
           << "  --headless  Disable the local video preview\n"
           << "  --help      Show this help message\n";
}

bool parse_integer(std::string_view text, int& value) {
    if (text.empty()) {
        return false;
    }

    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

bool fail(const std::string& message) {
    std::cerr << "monitor_sender: error: " << message << '\n';
    return false;
}

bool parse_options(int argc, char* argv[], Options& options) {
    std::map<std::string, std::string> values;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--headless") {
            if (options.headless) {
                return fail("option --headless was provided more than once");
            }
            options.headless = true;
            continue;
        }

        if (argument == "--help") {
            print_usage(std::cout);
            std::exit(EXIT_SUCCESS);
        }

        if (argument != "--pattern" && argument != "--width" &&
            argument != "--height" && argument != "--fps" &&
            argument != "--port" && argument != "--output" &&
            argument != "--duration" && argument != "--overlay-position") {
            return fail("unknown option '" + argument + "'");
        }
        if (i + 1 >= argc || std::string_view(argv[i + 1]).starts_with("--")) {
            return fail("missing value for " + argument);
        }
        if (!values.emplace(argument, argv[++i]).second) {
            return fail("option " + argument + " was provided more than once");
        }
    }

    const char* required[] = {
        "--pattern", "--width", "--height", "--fps",
        "--port", "--output", "--duration"
    };
    for (const char* option : required) {
        if (!values.contains(option)) {
            return fail(std::string("missing required option ") + option);
        }
    }

    options.pattern = values.at("--pattern");
    options.output = values.at("--output");

    if (options.pattern != "smpte" && options.pattern != "ball" &&
        options.pattern != "snow" && options.pattern != "zone-plate") {
        return fail("unsupported pattern '" + options.pattern + "'");
    }
    if (!parse_integer(values.at("--width"), options.width) ||
        !parse_integer(values.at("--height"), options.height)) {
        return fail("width and height must be integers");
    }
    if ((options.width != 640 || options.height != 360) &&
        (options.width != 800 || options.height != 450) &&
        (options.width != 960 || options.height != 540)) {
        return fail("unsupported resolution; use 640x360, 800x450, or 960x540");
    }
    if (!parse_integer(values.at("--fps"), options.fps) ||
        (options.fps != 5 && options.fps != 10 && options.fps != 15)) {
        return fail("unsupported frame rate; use 5, 10, or 15");
    }
    if (!parse_integer(values.at("--port"), options.port) ||
        options.port < 5000 || options.port > 5999) {
        return fail("port must be an integer between 5000 and 5999");
    }
    if (!parse_integer(values.at("--duration"), options.duration) ||
        options.duration <= 0) {
        return fail("duration must be a positive integer number of seconds");
    }
    if (options.duration > std::numeric_limits<int>::max() / options.fps) {
        return fail("duration is too large for the selected frame rate");
    }
    if (options.output.empty() || options.output.ends_with('/') ||
        options.output.size() < 4 ||
        options.output.substr(options.output.size() - 3) != ".ts") {
        return fail("output must be a file path ending in .ts");
    }
    if (values.contains("--overlay-position")) {
        options.overlay_position = values.at("--overlay-position");
    }
    if (options.overlay_position != "top-left" &&
        options.overlay_position != "top-center" &&
        options.overlay_position != "bottom-right") {
        return fail("unsupported overlay position '" + options.overlay_position + "'");
    }

    return true;
}

GstElement* make_element(const char* factory, const char* name) {
    GstElement* element = gst_element_factory_make(factory, name);
    if (element == nullptr) {
        std::cerr << "monitor_sender: error: required GStreamer element '"
                  << factory << "' is unavailable\n";
    }
    return element;
}

bool set_enum_property(GstElement* element, const char* property, const char* nick) {
    GParamSpec* spec = g_object_class_find_property(
        G_OBJECT_GET_CLASS(element), property);
    if (spec == nullptr || !G_IS_PARAM_SPEC_ENUM(spec)) {
        std::cerr << "monitor_sender: error: GStreamer property '"
                  << property << "' is unavailable on '"
                  << GST_ELEMENT_NAME(element) << "'\n";
        return false;
    }

    auto* enum_spec = G_PARAM_SPEC_ENUM(spec);
    const GEnumValue* value = g_enum_get_value_by_nick(enum_spec->enum_class, nick);
    if (value == nullptr) {
        std::cerr << "monitor_sender: error: unsupported value '" << nick
                  << "' for GStreamer property '" << property << "'\n";
        return false;
    }

    g_object_set(element, property, value->value, nullptr);
    return true;
}

bool add_tee_branch(GstElement* pipeline, GstElement* tee, const char* queue_name,
                    GstElement* sink, bool silent) {
    GstElement* queue = make_element("queue", queue_name);
    if (queue == nullptr) {
        return false;
    }

    gst_bin_add_many(GST_BIN(pipeline), queue, sink, nullptr);
    if (!gst_element_link(queue, sink)) {
        std::cerr << "monitor_sender: error: could not link queue '"
                  << queue_name << "' to its sink\n";
        return false;
    }

    GstPad* tee_pad = gst_element_request_pad_simple(tee, "src_%u");
    GstPad* queue_pad = gst_element_get_static_pad(queue, "sink");
    if (tee_pad == nullptr || queue_pad == nullptr ||
        gst_pad_link(tee_pad, queue_pad) != GST_PAD_LINK_OK) {
        std::cerr << "monitor_sender: error: could not connect tee branch '"
                  << queue_name << "'\n";
        if (tee_pad != nullptr) {
            gst_object_unref(tee_pad);
        }
        if (queue_pad != nullptr) {
            gst_object_unref(queue_pad);
        }
        return false;
    }

    gst_object_unref(tee_pad);
    gst_object_unref(queue_pad);
    if (silent) {
        g_object_set(sink, "sync", FALSE, nullptr);
    }
    return true;
}

// Create and connect the RTP/JPEG network branch.
bool add_network_branch(GstElement* pipeline, GstElement* tee,
                        const Options& options) {

    GstElement* queue = make_element("queue", "network-queue");
    GstElement* convert = make_element("videoconvert", "network-convert");
    GstElement* caps_filter = make_element("capsfilter", "network-caps");
    GstElement* encoder = make_element("jpegenc", "network-encoder");
    GstElement* payloader = make_element("rtpjpegpay", "network-payloader");
    GstElement* sink = make_element("udpsink", "network-sink");

    // Check that all required elements are available.
    GstElement* elements[] = {
        queue, convert, caps_filter, encoder, payloader, sink
    };

    for (GstElement* element : elements) {
        if (element == nullptr) {
            for (GstElement* created : elements) {
                if (created != nullptr) {
                    gst_object_unref(created);
                }
            }
            return false;
        }
    }

    // Add network elements to the main pipeline.
    gst_bin_add_many(GST_BIN(pipeline), queue, convert,
                     caps_filter, encoder, payloader, sink, nullptr);

    // Force I420 before JPEG encoding.
    GstCaps* caps = gst_caps_new_simple(
        "video/x-raw",
        "format", G_TYPE_STRING, "I420",
        nullptr);

    g_object_set(caps_filter, "caps", caps, nullptr);
    gst_caps_unref(caps);

    // Configure RTP payload type.
    g_object_set(payloader, "pt", 26u, nullptr);

    // Configure UDP destination using the selected port.
    g_object_set(sink,
                 "host", "127.0.0.1",
                 "port", options.port,
                 "sync", FALSE,
                 "async", FALSE,
                 nullptr);

    // Link all network elements.
    if (!gst_element_link_many(queue, convert, caps_filter,
                               encoder, payloader, sink, nullptr)) {
        std::cerr << "monitor_sender: error: could not link network branch\n";
        return false;
    }

    // Connect the network queue to the tee.
    GstPad* tee_pad = gst_element_request_pad_simple(tee, "src_%u");
    GstPad* queue_pad = gst_element_get_static_pad(queue, "sink");

    if (tee_pad == nullptr || queue_pad == nullptr ||
        gst_pad_link(tee_pad, queue_pad) != GST_PAD_LINK_OK) {

        std::cerr << "monitor_sender: error: could not connect network branch\n";

        if (tee_pad != nullptr) {
            gst_element_release_request_pad(tee, tee_pad);
            gst_object_unref(tee_pad);
        }

        if (queue_pad != nullptr) {
            gst_object_unref(queue_pad);
        }

        return false;
    }

    gst_object_unref(tee_pad);
    gst_object_unref(queue_pad);

    std::cout << "NETWORK_CONFIGURED codec=JPEG protocol=RTP/UDP"
              << " payload=26 host=127.0.0.1"
              << " port=" << options.port << '\n';

    return true;
}

// Create and connect the MPEG-TS recording branch.
bool add_recording_branch(GstElement* pipeline, GstElement* tee,
                          const Options& options) {

    GstElement* queue = make_element("queue", "recording-queue");
    GstElement* convert = make_element("videoconvert", "recording-convert");
    GstElement* caps_filter = make_element("capsfilter", "recording-caps");
    GstElement* encoder = make_element("x264enc", "recording-encoder");
    GstElement* parser = make_element("h264parse", "recording-parser");
    GstElement* muxer = make_element("mpegtsmux", "recording-muxer");
    GstElement* sink = make_element("filesink", "recording-sink");

    // Check that all required elements are available.
    GstElement* elements[] = {
        queue, convert, caps_filter, encoder, parser, muxer, sink
    };

    for (GstElement* element : elements) {
        if (element == nullptr) {
            for (GstElement* created : elements) {
                if (created != nullptr) {
                    gst_object_unref(created);
                }
            }
            return false;
        }
    }

    // Add recording elements to the pipeline.
    gst_bin_add_many(GST_BIN(pipeline), queue, convert,
                     caps_filter, encoder, parser, muxer,
                     sink, nullptr);

    // Force I420 before H.264 encoding.
    GstCaps* caps = gst_caps_new_simple(
        "video/x-raw",
        "format", G_TYPE_STRING, "I420",
        nullptr);

    g_object_set(caps_filter, "caps", caps, nullptr);
    gst_caps_unref(caps);

    // Reduce encoder latency to avoid blocking other branches.
    gst_util_set_object_arg(G_OBJECT(encoder),
                            "tune", "zerolatency");

    gst_util_set_object_arg(G_OBJECT(encoder),
                            "speed-preset", "ultrafast");

    // Configure the recording output path.
    g_object_set(sink,
                 "location", options.output.c_str(),
                 "sync", FALSE,
                 "async", FALSE,
                 nullptr);

    // Link all recording elements.
    if (!gst_element_link_many(queue, convert, caps_filter,
                               encoder, parser, muxer,
                               sink, nullptr)) {
        std::cerr << "monitor_sender: error: could not link recording branch\n";
        return false;
    }

    // Connect the recording queue to the tee.
    GstPad* tee_pad = gst_element_request_pad_simple(tee, "src_%u");
    GstPad* queue_pad = gst_element_get_static_pad(queue, "sink");

    if (tee_pad == nullptr || queue_pad == nullptr ||
        gst_pad_link(tee_pad, queue_pad) != GST_PAD_LINK_OK) {

        std::cerr << "monitor_sender: error: could not connect recording branch\n";

        if (tee_pad != nullptr) {
            gst_element_release_request_pad(tee, tee_pad);
            gst_object_unref(tee_pad);
        }

        if (queue_pad != nullptr) {
            gst_object_unref(queue_pad);
        }

        return false;
    }

    gst_object_unref(tee_pad);
    gst_object_unref(queue_pad);

    std::cout << "RECORDING_CONFIGURED codec=H264 container=MPEG-TS"
              << " output=" << options.output << '\n';

    return true;
}

bool build_pipeline(const Options& options, GstElement*& pipeline) {
    pipeline = gst_pipeline_new("monitor-sender");
    if (pipeline == nullptr) {
        std::cerr << "monitor_sender: error: could not create GStreamer pipeline\n";
        return false;
    }

    GstElement* source = make_element("videotestsrc", "video-source");
    GstElement* convert = make_element("videoconvert", "video-convert");
    GstElement* caps_filter = make_element("capsfilter", "video-caps");
    GstElement* labels = make_element("textoverlay", "team-overlay");
    GstElement* clock = make_element("timeoverlay", "elapsed-time-overlay");
    GstElement* tee = make_element("tee", "video-tee");
    if (source == nullptr || convert == nullptr || caps_filter == nullptr ||
        labels == nullptr || clock == nullptr || tee == nullptr) {
        GstElement* elements[] = {source, convert, caps_filter, labels, clock, tee};
        for (GstElement* element : elements) {
            if (element != nullptr) {
                gst_object_unref(element);
            }
        }
        return false;
    }

    gst_bin_add_many(GST_BIN(pipeline), source, convert, caps_filter,
                     labels, clock, tee, nullptr);

    if (!set_enum_property(source, "pattern", options.pattern.c_str()) ||
        !set_enum_property(labels, "halignment",
                           options.overlay_position == "top-left" ? "left" :
                           options.overlay_position == "bottom-right" ? "right" : "center") ||
        !set_enum_property(labels, "valignment",
                           options.overlay_position == "bottom-right" ? "bottom" : "top") ||
        !set_enum_property(clock, "time-mode", "elapsed-running-time") ||
        !set_enum_property(clock, "halignment", "right") ||
        !set_enum_property(clock, "valignment", "bottom")) {
        return false;
    }

    g_object_set(source, "is-live", TRUE, nullptr);
    const std::string label_text =
        "Kokou KOMBEDE | Ounissa SADAOUI | Aissatou CISS\n" +
        std::to_string(options.width) + "x" + std::to_string(options.height) +
        " @ " + std::to_string(options.fps) + " fps";
    g_object_set(labels, "text", label_text.c_str(),
                 "font-desc", "Sans, 14", "shaded-background", TRUE, nullptr);
    g_object_set(clock, "font-desc", "Sans, 12",
                 "shaded-background", TRUE, nullptr);

    GstCaps* caps = gst_caps_new_simple(
        "video/x-raw",
        "width", G_TYPE_INT, options.width,
        "height", G_TYPE_INT, options.height,
        "framerate", GST_TYPE_FRACTION, options.fps, 1,
        nullptr);
    g_object_set(caps_filter, "caps", caps, nullptr);
    gst_caps_unref(caps);

    if (!gst_element_link_many(source, convert, caps_filter,
                               labels, clock, tee, nullptr)) {
        std::cerr << "monitor_sender: error: could not link the common video pipeline\n";
        return false;
    }

    
    GstElement* preview = make_element(
        options.headless ? "fakesink" : "autovideosink",
        "preview-sink");

    if (preview == nullptr) {
        return false;
    }

    if (!add_tee_branch(pipeline, tee, "preview-queue",
                        preview, options.headless) ||
        !add_recording_branch(pipeline, tee, options) ||
        !add_network_branch(pipeline, tee, options)) {
        return false;
    }

    if (options.headless) {
        std::cout << "PREVIEW_MODE=headless\n";
    }

    return true;
}


struct RuntimeState {
    GMainLoop* loop;
    GstElement* pipeline;
    GstElement* overlay;
    std::string overlay_text;
    guint bus_watch_id = 0;
    guint duration_source_id = 0;
    guint dynamic_property_source_id = 0;
    unsigned int elapsed_seconds = 0;
    int result = EXIT_SUCCESS;
    bool graph_dumped = false;
};

gboolean handle_bus_message(GstBus*, GstMessage* message, gpointer user_data) {
    auto* runtime = static_cast<RuntimeState*>(user_data);

    switch (GST_MESSAGE_TYPE(message)) {
        case GST_MESSAGE_ERROR: {
            GError* error = nullptr;
            gchar* debug = nullptr;
            gst_message_parse_error(message, &error, &debug);
            std::cerr << "monitor_sender: error: "
                      << GST_OBJECT_NAME(GST_MESSAGE_SRC(message)) << ": "
                      << (error != nullptr ? error->message : "unknown GStreamer error")
                      << '\n';
            if (debug != nullptr && *debug != '\0') {
                std::cerr << "GStreamer debug: " << debug << '\n';
            }
            g_clear_error(&error);
            g_free(debug);
            runtime->result = EXIT_FAILURE;
            runtime->bus_watch_id = 0;
            g_main_loop_quit(runtime->loop);
            return G_SOURCE_REMOVE;
        }
        case GST_MESSAGE_WARNING: {
            GError* warning = nullptr;
            gchar* debug = nullptr;
            gst_message_parse_warning(message, &warning, &debug);
            std::cerr << "monitor_sender: warning: "
                      << GST_OBJECT_NAME(GST_MESSAGE_SRC(message)) << ": "
                      << (warning != nullptr ? warning->message : "unknown GStreamer warning")
                      << '\n';
            if (debug != nullptr && *debug != '\0') {
                std::cerr << "GStreamer debug: " << debug << '\n';
            }
            g_clear_error(&warning);
            g_free(debug);
            return G_SOURCE_CONTINUE;
        }
        case GST_MESSAGE_EOS:
            std::cout << "EOS_HANDLED=PASS\n";
            runtime->bus_watch_id = 0;
            g_main_loop_quit(runtime->loop);
            return G_SOURCE_REMOVE;
        case GST_MESSAGE_STATE_CHANGED:
            if (GST_MESSAGE_SRC(message) == GST_OBJECT(runtime->pipeline)) {
                GstState old_state;
                GstState new_state;
                GstState pending_state;
                gst_message_parse_state_changed(
                    message, &old_state, &new_state, &pending_state);
                std::cout << "PIPELINE_STATE="
                          << gst_element_state_get_name(new_state) << '\n';
                if (new_state == GST_STATE_PLAYING && !runtime->graph_dumped &&
                    g_getenv("GST_DEBUG_DUMP_DOT_DIR") != nullptr) {
                    gst_debug_bin_to_dot_file_with_ts(
                        GST_BIN(runtime->pipeline), GST_DEBUG_GRAPH_SHOW_ALL,
                        "monitor-sender");
                    runtime->graph_dumped = true;
                    std::cout << "PIPELINE_GRAPH_DUMPED=PASS\n";
                }
            }
            return G_SOURCE_CONTINUE;
        default:
            return G_SOURCE_CONTINUE;
    }
}

gboolean request_pipeline_eos(gpointer user_data) {
    auto* runtime = static_cast<RuntimeState*>(user_data);
    runtime->duration_source_id = 0;

    std::cout << "DURATION_EXPIRED=PASS\n";
    if (!gst_element_send_event(runtime->pipeline, gst_event_new_eos())) {
        std::cerr << "monitor_sender: error: could not send EOS to the pipeline\n";
        runtime->result = EXIT_FAILURE;
        g_main_loop_quit(runtime->loop);
    } else {
        std::cout << "EOS_REQUESTED=PASS\n";
    }
    return G_SOURCE_REMOVE;
}

gboolean update_dynamic_property(gpointer user_data) {
    auto* runtime = static_cast<RuntimeState*>(user_data);
    runtime->elapsed_seconds += 5;

    const std::string text = runtime->overlay_text + "\nRuntime: " +
                             std::to_string(runtime->elapsed_seconds) + " s";
    g_object_set(runtime->overlay, "text", text.c_str(), nullptr);
    std::cout << "DYNAMIC_PROPERTY element=team-overlay property=text "
              << "value=\"Runtime: " << runtime->elapsed_seconds << " s\"\n";
    return G_SOURCE_CONTINUE;
}

int run_pipeline(GstElement* pipeline, unsigned int duration_seconds) {
    GstBus* bus = gst_element_get_bus(pipeline);
    if (bus == nullptr) {
        std::cerr << "monitor_sender: error: could not access the GStreamer bus\n";
        return EXIT_FAILURE;
    }

    GstElement* overlay = gst_bin_get_by_name(GST_BIN(pipeline), "team-overlay");
    if (overlay == nullptr) {
        std::cerr << "monitor_sender: error: could not access the team text overlay\n";
        gst_object_unref(bus);
        return EXIT_FAILURE;
    }

    gchar* overlay_text = nullptr;
    g_object_get(overlay, "text", &overlay_text, nullptr);
    if (overlay_text == nullptr) {
        std::cerr << "monitor_sender: error: could not read the initial overlay text\n";
        gst_object_unref(overlay);
        gst_object_unref(bus);
        return EXIT_FAILURE;
    }

    RuntimeState runtime{
        g_main_loop_new(nullptr, FALSE),
        pipeline,
        overlay,
        overlay_text
    };
    g_free(overlay_text);
    if (runtime.loop == nullptr) {
        std::cerr << "monitor_sender: error: could not create the GLib main loop\n";
        gst_object_unref(overlay);
        gst_object_unref(bus);
        return EXIT_FAILURE;
    }

    runtime.bus_watch_id = gst_bus_add_watch(bus, handle_bus_message, &runtime);
    if (runtime.bus_watch_id == 0) {
        std::cerr << "monitor_sender: error: could not register the GStreamer bus watch\n";
        g_main_loop_unref(runtime.loop);
        gst_object_unref(overlay);
        gst_object_unref(bus);
        return EXIT_FAILURE;
    }

    const GstStateChangeReturn state = gst_element_set_state(pipeline, GST_STATE_PLAYING);
    if (state == GST_STATE_CHANGE_FAILURE) {
        std::cerr << "monitor_sender: error: pipeline failed to enter PLAYING state\n";
        runtime.result = EXIT_FAILURE;
    } else {
        runtime.duration_source_id =
            g_timeout_add_seconds(duration_seconds, request_pipeline_eos, &runtime);
        runtime.dynamic_property_source_id =
            g_timeout_add_seconds(5, update_dynamic_property, &runtime);
        if (runtime.duration_source_id == 0 ||
            runtime.dynamic_property_source_id == 0) {
            std::cerr << "monitor_sender: error: could not register runtime timers\n";
            runtime.result = EXIT_FAILURE;
        } else {
            std::cout << "SENDER_STATE=PLAYING\n";
            g_main_loop_run(runtime.loop);
        }
    }

    if (runtime.duration_source_id != 0) {
        g_source_remove(runtime.duration_source_id);
    }
    if (runtime.dynamic_property_source_id != 0) {
        g_source_remove(runtime.dynamic_property_source_id);
    }
    if (runtime.bus_watch_id != 0) {
        g_source_remove(runtime.bus_watch_id);
    }
    if (gst_element_set_state(pipeline, GST_STATE_NULL) == GST_STATE_CHANGE_FAILURE) {
        std::cerr << "monitor_sender: error: failed to stop the pipeline cleanly\n";
        runtime.result = EXIT_FAILURE;
    } else {
        std::cout << "SENDER_STATE=NULL\n";
    }

    g_main_loop_unref(runtime.loop);
    gst_object_unref(overlay);
    gst_object_unref(bus);
    return runtime.result;
}

}  // namespace

int main(int argc, char* argv[]) {
    Options options;
    if (!parse_options(argc, argv, options)) {
        print_usage(std::cerr);
        return EXIT_FAILURE;
    }

    gst_init(nullptr, nullptr);
    GstElement* pipeline = nullptr;
    if (!build_pipeline(options, pipeline)) {
        if (pipeline != nullptr) {
            gst_object_unref(pipeline);
        }
        return EXIT_FAILURE;
    }

    const int result = run_pipeline(pipeline, static_cast<unsigned int>(options.duration));
    gst_object_unref(pipeline);
    return result;
}
