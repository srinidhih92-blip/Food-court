# Saffron & Co. Food Court

The website is served by Flask and its order API uses the linked-list structures and list operations in the unchanged `../project.c` source.

## Run locally

1. Install Flask: `python -m pip install flask`
2. Make sure GCC is available on `PATH` (MinGW GCC works on Windows).
3. From this directory, run `python app.py`.
4. Open `http://127.0.0.1:5000`.

On startup, Flask compiles `c_bridge.c` into `order_core.exe` and keeps that C process running. The adapter includes the existing `project.c` and calls its `addToEnd` and `removeOrder` functions while managing the original `pending` and `completed` lists. It adds a web-friendly order creation function because the original `addOrder()` reads interactively from the console.

API routes: `GET /api/menu`, `GET /api/orders`, `POST /api/orders`, `POST /api/orders/<id>/complete`, `DELETE /api/orders/<id>`, and `GET /api/health`.

The order lists live in the C process memory and reset when the Flask process restarts, just like the original command-line program. The cart selection remains in browser local storage until submitted. Food photos and typography load from Unsplash and Google Fonts, so those visual assets need internet access.
