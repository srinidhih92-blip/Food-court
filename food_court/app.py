"""Flask API and page routes backed by the existing C linked-list logic."""

from __future__ import annotations

import os
import subprocess
import threading
from pathlib import Path

from flask import Flask, jsonify, render_template, request

ROOT = Path(__file__).resolve().parent
C_SOURCE = ROOT / "c_bridge.c"
PROJECT_SOURCE = ROOT.parent / "project.c"
BRIDGE_PATH = ROOT / "order_core.exe"

app = Flask(__name__)
_lock = threading.RLock()


def load_c_core():
    """Compile and start a persistent adapter around the user's project.c."""
    sources = [C_SOURCE, PROJECT_SOURCE]
    if not BRIDGE_PATH.exists() or any(
        source.stat().st_mtime > BRIDGE_PATH.stat().st_mtime for source in sources
    ):
        compiler = os.environ.get("CC", "gcc")
        subprocess.run(
            [compiler, "-O2", "-o", str(BRIDGE_PATH), str(C_SOURCE)],
            cwd=ROOT,
            check=True,
            capture_output=True,
            text=True,
        )
    process = subprocess.Popen(
        [str(BRIDGE_PATH)], cwd=ROOT, stdin=subprocess.PIPE,
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, encoding="utf-8",
        bufsize=1,
    )
    return CCore(process)


class CCore:
    """Serialize requests to one C process, preserving its linked-list state."""
    def __init__(self, process):
        self.process = process

    def call(self, command: str) -> list[str]:
        if self.process.poll() is not None:
            raise RuntimeError("The C order process has stopped.")
        self.process.stdin.write(command + "\n")
        self.process.stdin.flush()
        response = self.process.stdout.readline().rstrip("\r\n")
        if response == "BEGIN":
            rows = []
            while True:
                row = self.process.stdout.readline().rstrip("\r\n")
                if row == "END":
                    return rows
                if not row:
                    raise RuntimeError("The C order process returned an incomplete list.")
                rows.append(row)
        return [response]

    def create(self, customer: str, food_id: int, quantity: int) -> int:
        customer_hex = customer.encode("utf-8").hex()
        return int(self.call(f"A {food_id} {quantity} {customer_hex}")[0])

    def list_orders(self, completed: bool) -> list[dict]:
        rows = self.call("L 1" if completed else "L 0")
        orders = []
        for row in rows:
            _, order_id, customer_hex, food_hex, quantity, price, total = row.split("\t")
            orders.append({
                "id": int(order_id),
                "customer": bytes.fromhex(customer_hex).decode("utf-8", "replace"),
                "food": bytes.fromhex(food_hex).decode("utf-8", "replace"),
                "quantity": int(quantity), "unitPrice": int(price),
                "totalPrice": int(total),
                "status": "completed" if completed else "pending",
            })
        return orders

    def complete(self, order_id: int) -> bool:
        return self.call(f"M {order_id}")[0] == "1"

    def delete(self, order_id: int) -> bool:
        return self.call(f"D {order_id}")[0] == "1"

    def next_id(self) -> int:
        return int(self.call("N")[0])


CORE = load_c_core()
MENU = [
    ("Veg Burger", 80), ("Cheese Pizza", 150), ("Masala Dosa", 60),
    ("Veg Sandwich", 70), ("French Fries", 90), ("Fried Rice", 120),
    ("Veg Noodles", 110), ("Paneer Roll", 100), ("Samosa", 20),
    ("Veg Momos", 80), ("Ice Cream", 50), ("Chocolate Brownie", 90),
    ("Cold Coffee", 60), ("Fresh Lime Juice", 40), ("Milkshake", 100),
]


@app.get("/")
def dashboard():
    return render_template("index.html")


@app.get("/menu")
def menu():
    return render_template("menu.html")


@app.get("/order")
def order():
    return render_template("order.html")


@app.get("/orders")
def orders_page():
    return render_template("orders.html")


@app.get("/api/menu")
def get_menu():
    return jsonify([{"id": i + 1, "name": name, "price": price} for i, (name, price) in enumerate(MENU)])


@app.get("/api/orders")
def get_orders():
    with _lock:
        pending = CORE.list_orders(False)
        completed = CORE.list_orders(True)
        return jsonify({"orders": pending + completed, "pending": pending, "completed": completed})


@app.post("/api/orders")
def create_orders():
    payload = request.get_json(silent=True) or {}
    customer = str(payload.get("customer", "")).strip()
    items = payload.get("items", [])
    if not customer or len(customer) > 50:
        return jsonify(error="Enter a customer name of 1 to 50 characters."), 400
    if len(customer.encode("utf-8")) > 50:
        return jsonify(error="Customer name is longer than the C program's 50-byte field."), 400
    if not isinstance(items, list) or not items:
        return jsonify(error="Add at least one menu item."), 400

    normalized_items = []
    for item in items:
        try:
            food_id, quantity = int(item["foodId"]), int(item["quantity"])
        except (KeyError, TypeError, ValueError):
            return jsonify(error="Each item needs a valid foodId and quantity."), 400
        if not 1 <= food_id <= len(MENU) or not 1 <= quantity <= 10000:
            return jsonify(error="Food choice or quantity is outside the allowed range."), 400
        normalized_items.append((food_id, quantity))

    with _lock:
        created = []
        for food_id, quantity in normalized_items:
            order_id = CORE.create(customer, food_id, quantity)
            if not order_id:
                return jsonify(error="The C order core could not create this order."), 500
            name, price = MENU[food_id - 1]
            created.append({
                "id": order_id, "customer": customer, "food": name,
                "quantity": quantity, "unitPrice": price,
                "totalPrice": quantity * price, "status": "pending",
            })
        return jsonify(orders=created), 201


@app.post("/api/orders/<int:order_id>/complete")
def complete_order(order_id: int):
    with _lock:
        if not CORE.complete(order_id):
            return jsonify(error="Pending order not found."), 404
        return jsonify(orderId=order_id, status="completed")


@app.delete("/api/orders/<int:order_id>")
def delete_order(order_id: int):
    with _lock:
        if not CORE.delete(order_id):
            return jsonify(error="Pending order not found."), 404
        return jsonify(orderId=order_id, deleted=True)


@app.get("/api/health")
def health():
    return jsonify(status="ok", backend="Flask", c_core="loaded", next_order_id=CORE.next_id())


if __name__ == "__main__":
    app.run(debug=False, threaded=True)
