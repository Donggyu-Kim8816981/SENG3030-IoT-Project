"""
FILE          : control_panel.py
PROJECT       : SENG3030 Project Prototype - Control Panel
PROGRAMMERS   : Che-Ping Chien, Ritik Vyas
FIRST VERSION : 2026-12-08
DESCRIPTION   : Desktop control panel that tells our M5StickC devices which MQTT
                topics to subscribe to. It listens to every message on the
                class root topic, builds a list of topics that can be selected,
                and sends subscribe / unsubscribe control messages to a device.
                All broker settings, devices and default subscriptions come from
                config.json, so no topics are hardcoded.
"""

import json
import os
import queue
import sys
import time
import tkinter as tk
import uuid
from tkinter import messagebox, scrolledtext, ttk

import paho.mqtt.client as mqtt

# config file sits next to this script, unless a path is given on the command line
DEFAULT_CONFIG_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "config.json")

WINDOW_TITLE = "SENG3030 Control Panel"
WINDOW_SIZE = "1100x650"

# MQTT timing values
MQTT_KEEPALIVE_SECONDS = 60
RECONNECT_MIN_SECONDS = 1
RECONNECT_MAX_SECONDS = 30

# how often (ms) the GUI checks for events coming from the MQTT network thread
EVENT_POLL_MS = 100

LOG_HEIGHT_LINES = 8

# MQTT topic syntax
TOPIC_SEPARATOR = "/"
MULTI_LEVEL_WILDCARD = "#"
SINGLE_LEVEL_WILDCARD = "+"
QOS_AT_LEAST_ONCE = 1

# how payloads are shown in the topic tree
PREVIEW_MAX_CHARS = 60
TOPIC_TREE_COLUMNS = ("count", "value")

# event names passed from the MQTT thread to the GUI thread
EVENT_CONNECTED = "connected"
EVENT_DISCONNECTED = "disconnected"
EVENT_MESSAGE = "message"


def load_config(path):
    """
    Function    : load_config()
    Description : reads the JSON configuration file
    Parameters  : str path - full path of the config file
    Return      : dict - the configuration values
    """
    with open(path, "r", encoding="utf-8") as config_file:
        return json.load(config_file)


def payload_preview(payload):
    """
    Function    : payload_preview()
    Description : turns a message payload into a short line for the topic tree.
                  Binary data (such as audio bytes) is never decoded as text;
                  it is shown only as its size.
    Parameters  : bytes payload - the raw message
    Return      : str - the text to show
    """
    try:
        text = payload.decode("utf-8")
    except UnicodeDecodeError:
        return f"<{len(payload)} bytes>"

    if not all(ch.isprintable() or ch in "\r\n\t" for ch in text):
        return f"<{len(payload)} bytes>"

    text = " | ".join(text.splitlines())
    if len(text) > PREVIEW_MAX_CHARS:
        text = text[:PREVIEW_MAX_CHARS] + "..."
    return text


class MqttConnection:
    """
    Class       : MqttConnection
    Description : wraps the paho MQTT client. paho runs its network loop on its
                  own thread, so every callback only puts an event on a queue;
                  the GUI thread reads the queue and does the real work, because
                  tkinter must only be touched from the GUI thread.
    """

    def __init__(self, broker_config, event_queue):
        """
        Function    : __init__()
        Description : creates the paho client and sets up login, TLS and callbacks
        Parameters  : dict broker_config - the "broker" section of config.json
                      queue.Queue event_queue - where events for the GUI are placed
        Return      : none
        """
        self.broker_config = broker_config
        self.events = event_queue

        # a random suffix so two panels (or a restarted panel) never kick each other off
        client_id = f"control-panel-{broker_config['username']}-{uuid.uuid4().hex[:8]}"
        self.client = mqtt.Client(callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
                                  client_id=client_id)
        self.client.username_pw_set(broker_config["username"], broker_config["password"])
        if broker_config.get("use_tls", True):
            # uses the operating system's trusted root certificates (DigiCert for EMQX)
            self.client.tls_set()
        self.client.reconnect_delay_set(RECONNECT_MIN_SECONDS, RECONNECT_MAX_SECONDS)

        self.client.on_connect = self.on_connect
        self.client.on_disconnect = self.on_disconnect
        self.client.on_message = self.on_message

    def start(self):
        """
        Function    : start()
        Description : starts connecting in the background; paho keeps reconnecting
                      by itself if the connection drops
        Parameters  : none
        Return      : none
        """
        self.client.connect_async(self.broker_config["host"], int(self.broker_config["port"]),
                                  keepalive=MQTT_KEEPALIVE_SECONDS)
        self.client.loop_start()

    def stop(self):
        """
        Function    : stop()
        Description : disconnects cleanly and stops the network thread
        Parameters  : none
        Return      : none
        """
        self.client.disconnect()
        self.client.loop_stop()

    def is_connected(self):
        """
        Function    : is_connected()
        Description : tells whether the client is connected to the broker right now
        Parameters  : none
        Return      : bool - True when connected
        """
        return self.client.is_connected()

    def subscribe(self, topic):
        """
        Function    : subscribe()
        Description : subscribes the panel itself to a topic
        Parameters  : str topic - topic filter, wildcards allowed
        Return      : none
        """
        self.client.subscribe(topic, qos=QOS_AT_LEAST_ONCE)

    def publish(self, topic, payload, retain=False):
        """
        Function    : publish()
        Description : sends a message to the broker
        Parameters  : str topic - where to send it
                      str payload - the message text
                      bool retain - True to make the broker keep the message
        Return      : bool - True if the message was queued for sending
        """
        result = self.client.publish(topic, payload, qos=QOS_AT_LEAST_ONCE, retain=retain)
        return result.rc == mqtt.MQTT_ERR_SUCCESS

    def on_connect(self, client, userdata, flags, reason_code, properties):
        """
        Function    : on_connect()
        Description : paho callback (network thread) when the broker answers a connect
        Parameters  : paho callback arguments; reason_code tells success or failure
        Return      : none
        """
        if reason_code.is_failure:
            self.events.put((EVENT_DISCONNECTED, f"Connection refused: {reason_code}"))
        else:
            self.events.put((EVENT_CONNECTED, None))

    def on_disconnect(self, client, userdata, flags, reason_code, properties):
        """
        Function    : on_disconnect()
        Description : paho callback (network thread) when the connection is lost
        Parameters  : paho callback arguments; reason_code tells why
        Return      : none
        """
        self.events.put((EVENT_DISCONNECTED, f"Disconnected: {reason_code}"))

    def on_message(self, client, userdata, message):
        """
        Function    : on_message()
        Description : paho callback (network thread) for every received message.
                      The payload is kept as raw bytes because some topics
                      (e.g. mic/bytes) carry binary audio, not text.
        Parameters  : paho callback arguments; message holds topic and payload
        Return      : none
        """
        self.events.put((EVENT_MESSAGE, (message.topic, bytes(message.payload), message.retain)))


class ControlPanelApp:
    """
    Class       : ControlPanelApp
    Description : the main window of the control panel. Holds the configuration
                  and builds the user interface.
    """

    def __init__(self, root, config, config_path):
        """
        Function    : __init__()
        Description : stores the configuration and builds the window
        Parameters  : tk.Tk root - the main tkinter window
                      dict config - values loaded from config.json
                      str config_path - where the config was loaded from
        Return      : none
        """
        self.root = root
        self.config = config
        self.config_path = config_path

        self.root.title(WINDOW_TITLE)
        self.root.geometry(WINDOW_SIZE)

        self.status_text = tk.StringVar(value="Not connected")
        status_bar = tk.Label(self.root, textvariable=self.status_text, anchor="w",
                              relief="sunken", padx=6)
        status_bar.pack(side="bottom", fill="x")

        # activity log: connection changes and every control message sent
        self.log_box = scrolledtext.ScrolledText(self.root, height=LOG_HEIGHT_LINES, state="disabled")
        self.log_box.pack(side="bottom", fill="x", padx=6, pady=(0, 4))

        # left side: discovered topics, right side: device controls
        self.panes = ttk.PanedWindow(self.root, orient="horizontal")
        self.panes.pack(side="top", fill="both", expand=True, padx=6, pady=6)
        self.build_topic_tree()

        # start talking to the broker; events come back through the queue
        self.events = queue.Queue()
        broker = self.config["broker"]
        self.set_status(f"Connecting to {broker['host']}:{broker['port']} as {broker['username']}...")
        self.mqtt = MqttConnection(broker, self.events)
        self.mqtt.start()

        self.root.protocol("WM_DELETE_WINDOW", self.on_close)
        self.root.after(EVENT_POLL_MS, self.process_events)

    def build_topic_tree(self):
        """
        Function    : build_topic_tree()
        Description : builds the left pane: a tree of every topic seen on the
                      class root topic, with message count and latest value, and
                      the "selected topic" box filled in when a row is clicked
        Parameters  : none
        Return      : none
        """
        frame = ttk.LabelFrame(self.panes, text=f"Topics seen on {self.config['root_topic']}/#")
        self.panes.add(frame, weight=3)

        self.topic_tree = ttk.Treeview(frame, columns=TOPIC_TREE_COLUMNS, selectmode="browse")
        self.topic_tree.heading("#0", text="Topic")
        self.topic_tree.heading("count", text="Messages")
        self.topic_tree.heading("value", text="Last value")
        self.topic_tree.column("#0", width=320)
        self.topic_tree.column("count", width=80, anchor="e", stretch=False)
        self.topic_tree.column("value", width=300)

        scrollbar = ttk.Scrollbar(frame, orient="vertical", command=self.topic_tree.yview)
        self.topic_tree.configure(yscrollcommand=scrollbar.set)

        # the topic that subscribe / unsubscribe will use; can also be typed by hand
        selected_row = ttk.Frame(frame)
        selected_row.pack(side="bottom", fill="x", padx=4, pady=4)
        ttk.Label(selected_row, text="Selected topic:").pack(side="left")
        self.selected_topic = tk.StringVar()
        ttk.Entry(selected_row, textvariable=self.selected_topic).pack(side="left", fill="x",
                                                                       expand=True, padx=(4, 0))

        scrollbar.pack(side="right", fill="y")
        self.topic_tree.pack(side="left", fill="both", expand=True)
        self.topic_tree.bind("<<TreeviewSelect>>", self.on_topic_selected)

        # full topic path of a node -> message count received on exactly that topic
        self.topic_counts = {}

    def ensure_topic_node(self, topic):
        """
        Function    : ensure_topic_node()
        Description : makes sure a tree row exists for the topic and for every
                      parent level above it. Each row's id is its full topic path.
        Parameters  : str topic - full topic, e.g. SENG3030/Friday/user/sensors/imu
        Return      : str - the tree id of the topic's row
        """
        levels = topic.split(TOPIC_SEPARATOR)
        parent = ""
        for depth in range(len(levels)):
            node_id = TOPIC_SEPARATOR.join(levels[:depth + 1])
            if not self.topic_tree.exists(node_id):
                self.topic_tree.insert(parent, "end", iid=node_id, text=levels[depth],
                                       values=("", ""), open=depth < 2)
            parent = node_id
        return parent

    def record_topic_message(self, topic, payload):
        """
        Function    : record_topic_message()
        Description : adds the topic to the tree (if new) and updates its count
                      and latest value
        Parameters  : str topic - topic the message came in on
                      bytes payload - raw message bytes
        Return      : none
        """
        node_id = self.ensure_topic_node(topic)
        self.topic_counts[topic] = self.topic_counts.get(topic, 0) + 1
        self.topic_tree.item(node_id, values=(self.topic_counts[topic], payload_preview(payload)))

    def on_topic_selected(self, event):
        """
        Function    : on_topic_selected()
        Description : fills in the selected topic when a tree row is clicked.
                      A branch selects everything below it (branch/#);
                      a leaf selects just that one topic.
        Parameters  : tk event (unused)
        Return      : none
        """
        selection = self.topic_tree.selection()
        if not selection:
            return
        node_id = selection[0]
        if self.topic_tree.get_children(node_id):
            self.selected_topic.set(node_id + TOPIC_SEPARATOR + MULTI_LEVEL_WILDCARD)
        else:
            self.selected_topic.set(node_id)

    def set_status(self, text):
        """
        Function    : set_status()
        Description : shows a line of text in the status bar
        Parameters  : str text - what to show
        Return      : none
        """
        self.status_text.set(text)

    def log(self, text):
        """
        Function    : log()
        Description : adds a time-stamped line to the activity log
        Parameters  : str text - the line to add
        Return      : none
        """
        self.log_box.configure(state="normal")
        self.log_box.insert("end", f"[{time.strftime('%H:%M:%S')}] {text}\n")
        self.log_box.see("end")
        self.log_box.configure(state="disabled")

    def process_events(self):
        """
        Function    : process_events()
        Description : runs on the GUI thread every EVENT_POLL_MS and handles all
                      events the MQTT thread has queued since the last run
        Parameters  : none
        Return      : none
        """
        while True:
            try:
                event, data = self.events.get_nowait()
            except queue.Empty:
                break

            if event == EVENT_CONNECTED:
                self.on_connected()
            elif event == EVENT_DISCONNECTED:
                self.set_status(f"{data} - retrying...")
                self.log(data)
            elif event == EVENT_MESSAGE:
                self.on_message(*data)

        self.root.after(EVENT_POLL_MS, self.process_events)

    def on_connected(self):
        """
        Function    : on_connected()
        Description : called on the GUI thread after every (re)connect
        Parameters  : none
        Return      : none
        """
        broker = self.config["broker"]
        self.set_status(f"Connected to {broker['host']} as {broker['username']}")
        self.log("Connected to broker")

        # listen to everything in the class so the topic list can be built;
        # done on every connect because subscriptions are lost when the connection drops
        listen_topic = self.config["root_topic"] + TOPIC_SEPARATOR + MULTI_LEVEL_WILDCARD
        self.mqtt.subscribe(listen_topic)
        self.log(f"Listening on {listen_topic}")

    def on_message(self, topic, payload, retained):
        """
        Function    : on_message()
        Description : called on the GUI thread for every received message
        Parameters  : str topic - topic the message came in on
                      bytes payload - raw message bytes
                      bool retained - True if this is a stored (retained) message
        Return      : none
        """
        self.record_topic_message(topic, payload)

    def on_close(self):
        """
        Function    : on_close()
        Description : disconnects from the broker and closes the window
        Parameters  : none
        Return      : none
        """
        self.mqtt.stop()
        self.root.destroy()


def main():
    """
    Function    : main()
    Description : loads the configuration and starts the control panel window
    Parameters  : none (optional command line argument: path to a config file)
    Return      : int - process exit code
    """
    config_path = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_CONFIG_PATH

    root = tk.Tk()
    try:
        config = load_config(config_path)
    except (OSError, json.JSONDecodeError) as error:
        root.withdraw()
        messagebox.showerror(WINDOW_TITLE, f"Could not load config file:\n{config_path}\n\n{error}")
        return 1

    ControlPanelApp(root, config, config_path)
    root.mainloop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
