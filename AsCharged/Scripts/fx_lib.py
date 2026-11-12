"""Small helpers for building Niagara systems through the editor's Niagara toolset (no hand editing).

Written during the jam (2026-11-12). Used by make_fx.py. Every effect in the game is built by script,
like every set: run the script again and the assets are rebuilt.
"""
import json
import os
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import uemcp  # noqa: E402

T = "NiagaraToolsets.NiagaraToolset_System."
client = uemcp.Client()


def call(name, args):
    """One tool call. The editor refuses tools while it compiles a system; wait for it and ask again."""
    for _ in range(60):
        try:
            return client.tool(T + name, args)
        except RuntimeError as error:
            if "slow task" not in str(error) and "compile is in flight" not in str(error):
                raise
            time.sleep(2.0)
    raise RuntimeError(name + ": the editor stayed busy for two minutes")


def py(path):
    """Run a script file inside the editor, waiting while the editor is busy."""
    for _ in range(90):
        try:
            return client.python(path)
        except RuntimeError as error:
            if "slow task" not in str(error):
                raise
            time.sleep(2.0)
    raise RuntimeError(path + ": the editor stayed busy for three minutes")


def ref(path):
    return {"refPath": path}


def stack(system, emitter="None", script="None", module="None", inputs=None, renderer=-1):
    """A reference to a place in a system: an emitter, one of its scripts, a module in it, an input of that module."""
    out = {"system": ref(system), "emitterName": emitter, "scriptName": script, "moduleName": module, "rendererIndex": renderer}
    if inputs:
        out["inputNameStack"] = list(inputs)
    return out


def value(kind, payload):
    """An input value of a Niagara type: value('/Script/Niagara.NiagaraFloat', {'value': 2.0})."""
    return {"struct": ref(kind), "value": payload}


def f(x):
    return value("/Script/Niagara.NiagaraFloat", {"value": float(x)})


def v3(x, y, z):
    return value("/Script/CoreUObject.Vector3f", {"x": float(x), "y": float(y), "z": float(z)})


def v2(x, y):
    return value("/Script/CoreUObject.Vector2f", {"x": float(x), "y": float(y)})


def colour(r, g, b, a=1.0):
    return value("/Script/CoreUObject.LinearColor", {"r": float(r), "g": float(g), "b": float(b), "a": float(a)})


def hlsl(expression):
    return value("/Script/NiagaraEditor.NiagaraExt_StackInputData_HlslExpression", {"hlslExpression": expression})


def set_input(system, emitter, script, module, name, data):
    return call("SetStackInputData", {"stackInputRef": stack(system, emitter, script, module, [name]), "inputData": data})


def dump(obj, limit=6000):
    text = json.dumps(obj, indent=1) if not isinstance(obj, str) else obj
    print(text[:limit])
