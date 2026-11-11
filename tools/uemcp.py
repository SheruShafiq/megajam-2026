"""Talk to the Unreal editor's built-in MCP server from a shell.

Tool script prepared before the jam (Official Rules 7h). It holds no game content.

The editor serves MCP at http://127.0.0.1:8000/mcp when the "Unreal MCP" plugin is on and
its server is started (Editor Preferences > Agentic Workflows > Model Context Protocol, or
bAutoStartServer=True in Config/DefaultEditorPerProjectUserSettings.ini).

  python tools/uemcp.py info                         server and project the editor has open
  python tools/uemcp.py ready [ProjectName]          exit 0 once that project's editor accepts tool calls
  python tools/uemcp.py list                         native MCP tools
  python tools/uemcp.py call <tool> [json-args]      call a top-level tool; json-args may be @file.json or - (stdin)
  python tools/uemcp.py toolset <Toolset>            one line per tool in a toolset
  python tools/uemcp.py schema <Toolset.Tool>        a tool's description and input schema
  python tools/uemcp.py tool <Toolset.Tool> [json]   call a toolset tool (through call_tool)
  python tools/uemcp.py py <file.py> [json-args]     run a Python file inside the editor (execute_python);
                                                     prints the value of the file's last expression; json-args
                                                     reach the script as the dict ARGS

Images and audio in a result are written to --out (default: the system temp folder) and
their paths printed, so a frame can be opened and looked at.
"""
import argparse
import base64
import json
import os
import sys
import tempfile
import time
import urllib.error
import urllib.request

def default_url():
    """UE_MCP_URL if set, else the `unreal` server in the repo's .mcp.json, else the engine's default port."""
    if os.environ.get("UE_MCP_URL"):
        return os.environ["UE_MCP_URL"]
    config = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), ".mcp.json")
    try:
        with open(config, "r", encoding="utf-8-sig") as handle:
            return json.load(handle)["mcpServers"]["unreal"]["url"]
    except (OSError, KeyError, ValueError):
        return "http://127.0.0.1:8000/mcp"


URL = default_url()
PYTHON_TOOLSET = "editor_toolset.toolsets.python_scripting.PythonScriptingTools"
EXT = {"image/png": ".png", "image/jpeg": ".jpg", "image/webp": ".webp", "audio/wav": ".wav", "audio/ogg": ".ogg"}


class Client:
    def __init__(self, url=URL, timeout=300.0):
        self.url, self.timeout, self.session, self.next_id = url, timeout, None, 0
        self.info = self.request("initialize", {
            "protocolVersion": "2025-06-18", "capabilities": {},
            "clientInfo": {"name": "jam-uemcp", "version": "0.1"}})
        self.notify("notifications/initialized")

    def _post(self, payload):
        headers = {"Content-Type": "application/json", "Accept": "application/json, text/event-stream"}
        if self.session:
            headers["Mcp-Session-Id"] = self.session
        req = urllib.request.Request(self.url, data=json.dumps(payload).encode("utf-8"), headers=headers, method="POST")
        return urllib.request.urlopen(req, timeout=self.timeout)

    def notify(self, method, params=None):
        body = {"jsonrpc": "2.0", "method": method}
        if params is not None:
            body["params"] = params
        try:
            self._post(body).read()
        except urllib.error.HTTPError as err:
            if err.code not in (202, 204):
                raise

    def request(self, method, params=None):
        self.next_id += 1
        wanted = self.next_id
        body = {"jsonrpc": "2.0", "id": wanted, "method": method}
        if params is not None:
            body["params"] = params
        with self._post(body) as resp:
            self.session = resp.headers.get("Mcp-Session-Id") or self.session
            kind = resp.headers.get("content-type", "")
            if "text/event-stream" in kind:
                message = None
                for raw in resp:  # server-sent events: keep the message that answers our id
                    line = raw.decode("utf-8").rstrip("\r\n")
                    if line.startswith("data:"):
                        event = json.loads(line[5:].strip())
                        if event.get("id") == wanted:
                            message = event
                if message is None:
                    raise RuntimeError("stream ended without a response")
            else:
                message = json.loads(resp.read().decode("utf-8"))
        if "error" in message:
            raise RuntimeError(json.dumps(message["error"], indent=1))
        return message.get("result", {})

    def run_python_file(self, path, args=None):
        """Run a Python file in the editor (execute_python). With args, the script sees them as ARGS."""
        with open(path, "r", encoding="utf-8-sig") as handle:
            source = handle.read()
        if args is not None:
            source = "import json as _json\nARGS = _json.loads(" + repr(json.dumps(args)) + ")\n" + source
        return self.request("tools/call", {"name": "call_tool", "arguments": {
            "toolset_name": PYTHON_TOOLSET, "tool_name": "execute_python",
            "arguments": {"script": {"content": source, "language": "Python"}}}})

    def python(self, path, args=None):
        """run_python_file, returning the script's last expression as Python data."""
        result = self.run_python_file(path, args)
        texts = [b.get("text", "") for b in result.get("content", []) if b.get("type") == "text"]
        if result.get("isError"):
            raise RuntimeError(f"{path}: " + " ".join(texts))
        if not texts:
            return None
        value = texts[0]
        for _ in range(2):  # the value arrives as {"returnValue": "<json string>"}
            try:
                value = json.loads(value) if isinstance(value, str) else value
            except ValueError:
                break
            if isinstance(value, dict) and set(value) == {"returnValue"}:
                value = value["returnValue"]
        return value

    def tool(self, full_name, arguments=None, save_to=None):
        """Call Toolset.Tool from a script; returns its returnValue (or the raw text).

        With save_to, the first image or audio block in the result is written to that path."""
        toolset, _, tool = full_name.rpartition(".")
        result = self.request("tools/call", {"name": "call_tool", "arguments": {
            "toolset_name": toolset, "tool_name": tool, "arguments": arguments or {}}})
        texts = [b.get("text", "") for b in result.get("content", []) if b.get("type") == "text"]
        if result.get("isError"):
            raise RuntimeError(f"{full_name}: " + " ".join(texts))
        if save_to:
            for block in result.get("content", []):
                if block.get("type") in ("image", "audio"):
                    with open(save_to, "wb") as handle:
                        handle.write(base64.b64decode(block.get("data", "")))
                    break
        if not texts:
            return None
        try:
            parsed = json.loads(texts[0])
        except ValueError:
            return texts[0]
        return parsed.get("returnValue", parsed) if isinstance(parsed, dict) else parsed


def read_args(text):
    if text is None:
        return {}
    if text == "-":
        return json.loads(sys.stdin.read())
    if text.startswith("@"):
        with open(text[1:], "r", encoding="utf-8-sig") as handle:
            return json.load(handle)
    return json.loads(text)


def show(result, out_dir, label):
    """Print a tools/call result; write media blocks to files and print where they went."""
    os.makedirs(out_dir, exist_ok=True)
    stamp = time.strftime("%H%M%S")
    for index, block in enumerate(result.get("content", [])):
        kind = block.get("type")
        if kind == "text":
            print(block.get("text", ""))
        elif kind in ("image", "audio"):
            ext = EXT.get(block.get("mimeType", ""), ".bin")
            path = os.path.join(out_dir, f"{label}_{stamp}_{index}{ext}")
            with open(path, "wb") as handle:
                handle.write(base64.b64decode(block.get("data", "")))
            print(f"[{kind} saved] {path}")
        else:
            print(json.dumps(block, indent=1))
    if "structuredContent" in result and not result.get("content"):
        print(json.dumps(result["structuredContent"], indent=1))
    if result.get("isError"):
        print("[tool reported an error]", file=sys.stderr)
        return 1
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", choices=["info", "ready", "list", "call", "tool", "toolset", "schema", "py"])
    parser.add_argument("name", nargs="?")
    parser.add_argument("args", nargs="?")
    parser.add_argument("--out", default=os.path.join(tempfile.gettempdir(), "uemcp"))
    parser.add_argument("--timeout", type=float, default=300.0)
    opts = parser.parse_args()
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")

    try:
        client = Client(timeout=opts.timeout)
    except (urllib.error.URLError, ConnectionError) as err:
        print(f"Cannot reach the editor's MCP server at {URL}: {err}", file=sys.stderr)
        return 3

    if opts.command == "info":
        print(json.dumps(client.info, indent=1))
        return 0
    if opts.command == "ready":  # exit 0 only when this project's editor answers and accepts tool calls
        project = client.info.get("_meta", {}).get("com.epicgames.unrealengine/instance", {}).get("projectName")
        if opts.name and project != opts.name:
            print(f"another project answers on this port: {project}")
            return 4
        try:
            client.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
        except RuntimeError as err:
            print("busy:", str(err)[:160])
            return 5
        print("ready:", project)
        return 0
    if opts.command == "list":
        cursor, tools = None, []
        while True:
            page = client.request("tools/list", {"cursor": cursor} if cursor else {})
            tools += page.get("tools", [])
            cursor = page.get("nextCursor")
            if not cursor:
                break
        for tool in tools:
            print(f"{tool['name']}: {(tool.get('description') or '').strip().splitlines()[0] if tool.get('description') else ''}")
        print(f"[{len(tools)} tools]")
        return 0
    if not opts.name:
        parser.error("a tool name is required")
    arguments = read_args(opts.args)
    if opts.command == "toolset":  # the tools of one toolset, one line each
        result = client.request("tools/call", {"name": "describe_toolsets", "arguments": {"toolset_names": [opts.name]}})
        described = json.loads(result["content"][0]["text"])
        for toolset in described.get("toolsets", {}).values():
            print(toolset.get("description", "").strip())
            for tool in toolset.get("tools", []):
                first = (tool.get("description") or "").strip().splitlines()[0] if tool.get("description") else ""
                print(f"  {tool['name'].rsplit('.', 1)[-1]}: {first}")
        if described.get("errors"):
            print(json.dumps(described["errors"], indent=1))
        return 0
    if opts.command == "schema":  # full description and input schema of one tool (Toolset.Tool)
        result = client.request("tools/call", {"name": "describe_tools", "arguments": {"tool_names": [opts.name]}})
        described = json.loads(result["content"][0]["text"])
        for tool in described.get("tools", {}).values():
            print(tool.get("description", "").strip())
            print("INPUT:", json.dumps(tool.get("inputSchema"), indent=1))
        if described.get("errors"):
            print(json.dumps(described["errors"], indent=1))
        return 0
    if opts.command == "py":  # run a Python file inside the editor; prints the value of its last expression
        result = client.run_python_file(opts.name, read_args(opts.args) if opts.args else None)
        return show(result, opts.out, "py")
    if opts.command == "tool":
        toolset, _, tool = opts.name.rpartition(".")
        result = client.request("tools/call", {"name": "call_tool", "arguments": {
            "toolset_name": toolset, "tool_name": tool, "arguments": arguments}})
    else:
        result = client.request("tools/call", {"name": opts.name, "arguments": arguments})
    return show(result, opts.out, opts.name.replace("/", "_").replace(".", "_"))


if __name__ == "__main__":
    sys.exit(main())
