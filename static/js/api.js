/* ==========================================================================
   Smart Travel & Trip Planner — Core API Client, Session & Shared Layout
   ========================================================================== */

const STP = (() => {
  const TOKEN_KEY = "stp_token";
  const USER_KEY = "stp_user";

  const DEST_IMAGE_MAP = {
    paris: "/static/images/paris.jpg",
    dubai: "/static/images/dubai.jpg",
    maldives: "/static/images/maldives.jpg",
    switzerland: "/static/images/switzerland.jpg",
    bali: "/static/images/bali.jpg",
    istanbul: "/static/images/istanbul.jpg",
    london: "/static/images/london.jpg",
    rome: "/static/images/rome.jpg"
  };

  function getToken() {
    return localStorage.getItem(TOKEN_KEY) || "";
  }

  function getUser() {
    try {
      const raw = localStorage.getItem(USER_KEY);
      return raw ? JSON.parse(raw) : null;
    } catch {
      return null;
    }
  }

  function setSession(token, user) {
    if (token) localStorage.setItem(TOKEN_KEY, token);
    if (user) localStorage.setItem(USER_KEY, JSON.stringify(user));
  }

  function clearSession() {
    localStorage.removeItem(TOKEN_KEY);
    localStorage.removeItem(USER_KEY);
  }

  function isAdmin() {
    const u = getUser();
    return Boolean(u && String(u.role || "").toLowerCase() === "admin");
  }

  async function request(path, options = {}) {
    const headers = Object.assign({ "Content-Type": "application/json" }, options.headers || {});
    const token = getToken();
    if (token) headers["Authorization"] = `Bearer ${token}`;

    const res = await fetch(path, {
      ...options,
      headers,
      credentials: "include"
    });

    const text = await res.text();
    let data = {};
    try {
      data = text ? JSON.parse(text) : {};
    } catch {
      data = { raw: text };
    }

    if (!res.ok) {
      const msg = data.error || data.message || `Request failed (${res.status})`;
      throw new Error(msg);
    }
    return data;
  }

  function toast(message, type = "info") {
    let container = document.getElementById("toast-container");
    if (!container) {
      container = document.createElement("div");
      container.id = "toast-container";
      document.body.appendChild(container);
    }
    const el = document.createElement("div");
    el.className = `toast ${type}`;
    el.textContent = message;
    container.appendChild(el);
    setTimeout(() => el.remove(), 3600);
  }

  function getDestinationImage(dest) {
    const name = String((dest && (dest.name || dest.destination_name)) || "").toLowerCase();
    for (const key of Object.keys(DEST_IMAGE_MAP)) {
      if (name.includes(key)) return DEST_IMAGE_MAP[key];
    }
    if (dest && dest.image_path && !dest.image_path.includes("placeholder")) {
      return dest.image_path;
    }
    return "/static/images/default-travel.svg";
  }

  function fallbackImgAttr() {
    return `onerror="this.onerror=null;this.src='/static/images/default-travel.svg';"`;
  }

  function money(val) {
    const n = Number(val || 0);
    return "$" + n.toLocaleString("en-US", { maximumFractionDigits: 0 });
  }

  function escapeHtml(str) {
    return String(str ?? "")
      .replace(/&/g, "&amp;")
      .replace(/</g, "&lt;")
      .replace(/>/g, "&gt;")
      .replace(/"/g, "&quot;");
  }

  function statusBadge(status) {
    const s = String(status || "Pending").toLowerCase();
    if (s === "confirmed" || s === "completed") return `<span class="badge badge-success">${escapeHtml(status)}</span>`;
    if (s === "cancelled") return `<span class="badge badge-danger">${escapeHtml(status)}</span>`;
    return `<span class="badge badge-warning">${escapeHtml(status || "Pending")}</span>`;
  }

  function extractArray(data, keys) {
    if (Array.isArray(data)) return data;
    for (const k of keys) {
      if (data && Array.isArray(data[k])) return data[k];
    }
    return [];
  }

  async function logout() {
    try {
      await request("/api/auth/logout", { method: "POST" });
    } catch {
      // Ignore network errors on logout
    }
    clearSession();
    toast("Signed out successfully.", "success");
    window.location.href = "/login";
  }

  function renderLayout(activePage) {
    const user = getUser();
    const navMount = document.getElementById("navbar-mount");
    if (navMount) {
      const links = [
        { id: "dashboard", href: "/dashboard", label: "Dashboard" },
        { id: "explore", href: "/explore", label: "Explore" },
        { id: "plan-trip", href: "/plan-trip", label: "Plan Trip" },
        { id: "my-trips", href: "/my-trips", label: "My Trips" },
        { id: "favorites", href: "/favorites", label: "Favorites" },
        { id: "budget", href: "/budget-calculator", label: "Budget" },
        { id: "trip-history", href: "/trip-history", label: "History" }
      ];
      if (isAdmin()) {
        links.push({ id: "admin", href: "/admin", label: "Admin" });
      }

      const initials = user
        ? String(user.full_name || user.name || user.email || "U").slice(0, 2).toUpperCase()
        : "";

      navMount.innerHTML = `
        <header class="navbar">
          <div class="nav-inner">
            <a href="/" class="brand">
              <span class="brand-icon">✈</span>
              <span>Smart Travel</span>
            </a>

            <button class="mobile-toggle" id="mobile-nav-btn" aria-label="Menu">☰</button>

            <ul class="nav-links" id="nav-links-list">
              ${links.map(l => `<li><a href="${l.href}" class="${activePage === l.id ? "active" : ""}">${l.label}</a></li>`).join("")}
            </ul>

            <div class="nav-actions">
              ${user ? `
                <a href="/profile" class="nav-user-pill">
                  <span class="nav-avatar">${escapeHtml(initials)}</span>
                  <span>${escapeHtml(user.full_name || user.name || "Traveler")}</span>
                </a>
                <button class="btn btn-secondary btn-sm" id="logout-btn">Logout</button>
              ` : `
                <a href="/login" class="btn btn-ghost btn-sm">Login</a>
                <a href="/register" class="btn btn-primary btn-sm">Get Started</a>
              `}
            </div>
          </div>
        </header>
      `;

      const toggleBtn = document.getElementById("mobile-nav-btn");
      const list = document.getElementById("nav-links-list");
      if (toggleBtn && list) {
        toggleBtn.addEventListener("click", () => list.classList.toggle("open"));
      }
      const logoutBtn = document.getElementById("logout-btn");
      if (logoutBtn) logoutBtn.addEventListener("click", logout);
    }

    const footerMount = document.getElementById("footer-mount");
    if (footerMount) {
      footerMount.innerHTML = `
        <footer class="footer">
          <p><strong>Smart Travel &amp; Trip Planner</strong> &middot; C++ Crow Backend &middot; MySQL 8.4 &middot; Data Structures (Graph, Hash Table, Linked List, Queue, Stack, Search &amp; Sort)</p>
        </footer>
      `;
    }
  }

  return {
    getToken,
    getUser,
    setSession,
    clearSession,
    isAdmin,
    request,
    toast,
    getDestinationImage,
    fallbackImgAttr,
    money,
    escapeHtml,
    statusBadge,
    extractArray,
    logout,
    renderLayout
  };
})();
