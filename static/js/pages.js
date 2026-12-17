/* ==========================================================================
   Smart Travel & Trip Planner — Page Controllers (All 14 Pages)
   ========================================================================== */

document.addEventListener("DOMContentLoaded", () => {
  const page = document.body.dataset.page || "";
  STP.renderLayout(page);

  const handlers = {
    splash: initSplashPage,
    login: initLoginPage,
    register: initRegisterPage,
    dashboard: initDashboardPage,
    explore: initExplorePage,
    destination: initDestinationDetailsPage,
    "plan-trip": initPlanTripPage,
    "booking-confirmation": initBookingConfirmationPage,
    "my-trips": initMyTripsPage,
    favorites: initFavoritesPage,
    profile: initProfilePage,
    budget: initBudgetPage,
    "trip-history": initTripHistoryPage,
    admin: initAdminPage
  };

  if (handlers[page]) {
    handlers[page]();
  }
});

/* ---------------- Helper: Destination Card HTML ---------------- */
function renderDestinationCard(d, favIds = new Set()) {
  const id = d.id || d.destination_id;
  const isFav = favIds.has(Number(id));
  const img = STP.getDestinationImage(d);
  return `
    <article class="dest-card">
      <div class="dest-media">
        <img src="${img}" alt="${STP.escapeHtml(d.name)}" ${STP.fallbackImgAttr()} />
        <span class="dest-rating-pill">★ ${Number(d.rating || 4.5).toFixed(1)}</span>
        <button class="dest-fav-btn ${isFav ? "active" : ""}" data-fav-id="${id}" title="Toggle Favorite">
          ${isFav ? "♥" : "♡"}
        </button>
      </div>
      <div class="dest-body">
        <div class="dest-meta">
          <span class="badge badge-purple">${STP.escapeHtml(d.category_name || d.category || "Travel")}</span>
          <span class="badge badge-blue">Popularity ${d.popularity || 90}%</span>
        </div>
        <h3 class="dest-title">${STP.escapeHtml(d.name)}</h3>
        <div class="dest-country">📍 ${STP.escapeHtml(d.country || "")}</div>
        <p class="dest-desc">${STP.escapeHtml(d.description || "Curated destination ready for your next trip.")}</p>
        <div class="dest-footer">
          <div class="dest-price">${STP.money(d.estimated_budget || d.budget)} <span>est.</span></div>
          <a href="/destination?id=${id}" class="btn btn-primary btn-sm">Details →</a>
        </div>
      </div>
    </article>
  `;
}

function bindFavoriteButtons(rootEl, favIds) {
  rootEl.querySelectorAll("[data-fav-id]").forEach(btn => {
    btn.addEventListener("click", async (e) => {
      e.preventDefault();
      if (!STP.getUser()) {
        STP.toast("Please log in to save favorites.", "error");
        window.location.href = "/login";
        return;
      }
      const destId = Number(btn.dataset.favId);
      const isFav = favIds.has(destId);
      try {
        if (isFav) {
          await STP.request(`/api/favorites/${destId}`, { method: "DELETE" });
          favIds.delete(destId);
          btn.classList.remove("active");
          btn.textContent = "♡";
          STP.toast("Removed from favorites.");
        } else {
          await STP.request("/api/favorites", {
            method: "POST",
            body: JSON.stringify({ destination_id: destId })
          });
          favIds.add(destId);
          btn.classList.add("active");
          btn.textContent = "♥";
          STP.toast("Added to favorites!", "success");
        }
      } catch (err) {
        STP.toast(err.message, "error");
      }
    });
  });
}

async function fetchFavoriteIds() {
  const favIds = new Set();
  if (!STP.getUser()) return favIds;
  try {
    const data = await STP.request("/api/favorites");
    const list = STP.extractArray(data, ["favorites", "destinations", "items"]);
    list.forEach(item => favIds.add(Number(item.destination_id || item.id)));
  } catch { /* ignore */ }
  return favIds;
}

/* ==========================================================================
   1. Welcome / Splash Page
   ========================================================================== */
async function initSplashPage() {
  const grid = document.getElementById("splash-destinations");
  if (!grid) return;
  try {
    const data = await STP.request("/api/destinations?sort_by=rating&order=desc");
    const list = STP.extractArray(data, ["destinations", "items"]).slice(0, 4);
    grid.innerHTML = list.map(d => renderDestinationCard(d)).join("");
    const favIds = await fetchFavoriteIds();
    bindFavoriteButtons(grid, favIds);
  } catch (err) {
    grid.innerHTML = `<div class="empty-state">Unable to load live destinations: ${STP.escapeHtml(err.message)}</div>`;
  }
}

/* ==========================================================================
   2. Login Page
   ========================================================================== */
function initLoginPage() {
  const form = document.getElementById("login-form");
  const errBox = document.getElementById("login-error");

  document.getElementById("fill-customer")?.addEventListener("click", () => {
    document.getElementById("email").value = "ayesha@smarttravel.local";
    document.getElementById("password").value = "Travel@123";
  });

  document.getElementById("fill-admin")?.addEventListener("click", () => {
    document.getElementById("email").value = "admin@smarttravel.local";
    document.getElementById("password").value = "Admin@123";
  });

  form?.addEventListener("submit", async (e) => {
    e.preventDefault();
    errBox.textContent = "";
    const email = document.getElementById("email").value.trim();
    const password = document.getElementById("password").value;

    if (!email || !password) {
      errBox.textContent = "Please enter both email and password.";
      return;
    }

    const submitBtn = form.querySelector('button[type="submit"]');
    const origLabel = submitBtn ? submitBtn.textContent : "Sign In";
    if (submitBtn) {
      submitBtn.disabled = true;
      submitBtn.textContent = "Signing in...";
    }

    try {
      const res = await STP.request("/api/auth/login", {
        method: "POST",
        body: JSON.stringify({ email, password })
      });
      const token = res.token || res.session_token || "";
      const user = res.user || { email, role: res.role || "customer", full_name: res.full_name || email };
      STP.setSession(token, user);
      const isAdm = String(user.role).toLowerCase() === "admin";
      if (submitBtn) submitBtn.textContent = isAdm ? "✓ Opening Admin..." : "✓ Opening Dashboard...";
      STP.toast(`Signed in as ${user.full_name || email}!`, "success");
      setTimeout(() => {
        window.location.href = isAdm ? "/admin" : "/dashboard";
      }, 350);
    } catch (err) {
      if (submitBtn) {
        submitBtn.disabled = false;
        submitBtn.textContent = origLabel;
      }
      errBox.textContent = err.message;
    }
  });
}

/* ==========================================================================
   3. Registration Page
   ========================================================================== */
function initRegisterPage() {
  const form = document.getElementById("register-form");
  const errBox = document.getElementById("register-error");

  form?.addEventListener("submit", async (e) => {
    e.preventDefault();
    errBox.textContent = "";

    const full_name = document.getElementById("full_name").value.trim();
    const email = document.getElementById("email").value.trim();
    const phone = document.getElementById("phone").value.trim();
    const password = document.getElementById("password").value;
    const confirm = document.getElementById("confirm_password").value;

    if (full_name.length < 2) {
      errBox.textContent = "Please enter your full name.";
      return;
    }
    if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email)) {
      errBox.textContent = "Please enter a valid email address.";
      return;
    }
    if (password.length < 6) {
      errBox.textContent = "Password must be at least 6 characters.";
      return;
    }
    if (password !== confirm) {
      errBox.textContent = "Passwords do not match.";
      return;
    }

    try {
      const res = await STP.request("/api/auth/register", {
        method: "POST",
        body: JSON.stringify({ full_name, email, phone, password })
      });
      if (res.token && res.user) {
        STP.setSession(res.token, res.user);
        STP.toast("Account created!", "success");
        window.location.href = "/dashboard";
      } else {
        STP.toast("Account registered! Please sign in.", "success");
        window.location.href = "/login";
      }
    } catch (err) {
      errBox.textContent = err.message;
    }
  });
}

/* ==========================================================================
   4. Home Dashboard
   ========================================================================== */
async function initDashboardPage() {
  const user = STP.getUser();
  const titleEl = document.getElementById("dash-greeting");
  if (titleEl && user) {
    titleEl.textContent = `Welcome back, ${user.full_name || user.name || "Traveler"}!`;
  }

  try {
    const [destRes, favIds] = await Promise.all([
      STP.request("/api/destinations?sort_by=rating&order=desc"),
      fetchFavoriteIds()
    ]);
    const destinations = STP.extractArray(destRes, ["destinations", "items"]);
    document.getElementById("stat-destinations").textContent = destinations.length;
    document.getElementById("stat-favorites").textContent = favIds.size;

    const topGrid = document.getElementById("dash-top-destinations");
    topGrid.innerHTML = destinations.slice(0, 3).map(d => renderDestinationCard(d, favIds)).join("");
    bindFavoriteButtons(topGrid, favIds);

    if (user) {
      const [tripsRes, stackRes] = await Promise.allSettled([
        STP.request("/api/trips"),
        STP.request("/api/actions/history")
      ]);
      if (tripsRes.status === "fulfilled") {
        const trips = STP.extractArray(tripsRes.value, ["trips", "items"]);
        document.getElementById("stat-trips").textContent = trips.length;
      }
      if (stackRes.status === "fulfilled") {
        const actions = STP.extractArray(stackRes.value, ["history", "actions", "stack"]);
        document.getElementById("stat-actions").textContent = actions.length;
        const listEl = document.getElementById("dash-recent-actions");
        if (listEl) {
          listEl.innerHTML = actions.length
            ? actions.slice(0, 5).map(a => `
                <div style="display:flex;justify-content:space-between;padding:0.65rem 0;border-bottom:1px solid var(--border);">
                  <span><strong>${STP.escapeHtml(a.action_type || a.type || "Action")}</strong> — ${STP.escapeHtml(a.description || a.details || "")}</span>
                  <span class="badge badge-neutral">${STP.escapeHtml(a.timestamp || "")}</span>
                </div>
              `).join("")
            : `<p class="empty-state">No recent actions recorded yet.</p>`;
        }
      }
    }
  } catch (err) {
    STP.toast(err.message, "error");
  }
}

/* ==========================================================================
   5. Explore Destinations (Search, Sort, Hash Table Lookup, Graph Routes)
   ========================================================================== */
async function initExplorePage() {
  const grid = document.getElementById("explore-grid");
  const searchInput = document.getElementById("explore-search");
  const categorySelect = document.getElementById("explore-category");
  const sortSelect = document.getElementById("explore-sort");
  const algoSelect = document.getElementById("explore-algo");
  const metaBadge = document.getElementById("explore-meta");

  const fromSelect = document.getElementById("route-from");
  const toSelect = document.getElementById("route-to");
  const favIds = await fetchFavoriteIds();

  // Load categories
  try {
    const catData = await STP.request("/api/categories");
    const cats = STP.extractArray(catData, ["categories", "items"]);
    cats.forEach(c => {
      const opt = document.createElement("option");
      opt.value = c.id || c.category_id || c.name;
      opt.textContent = c.name || c.category_name;
      categorySelect.appendChild(opt);
    });
  } catch { /* ignore */ }

  async function loadDestinations() {
    const q = searchInput.value.trim();
    const cat = categorySelect.value;
    const [sort_by, order] = sortSelect.value.split(":");
    const algo = algoSelect.value;

    const params = new URLSearchParams();
    if (q) params.set("q", q);
    if (cat) params.set("category_id", cat);
    params.set("sort_by", sort_by);
    params.set("order", order);
    params.set("algo", algo);

    try {
      const data = await STP.request(`/api/destinations?${params.toString()}`);
      const list = STP.extractArray(data, ["destinations", "items"]);
      metaBadge.textContent = `${list.length} destinations · Sorted via ${algo === "bubble" ? "Bubble Sort" : "Merge Sort"}`;

      grid.innerHTML = list.length
        ? list.map(d => renderDestinationCard(d, favIds)).join("")
        : `<div class="empty-state">No destinations matched your filters.</div>`;
      bindFavoriteButtons(grid, favIds);

      // Populate route selectors once
      if (fromSelect.options.length <= 1 && list.length) {
        list.forEach(d => {
          const id = d.id || d.destination_id;
          const label = `${d.name}, ${d.country}`;
          fromSelect.add(new Option(label, id));
          toSelect.add(new Option(label, id));
        });
        if (toSelect.options.length > 2) toSelect.selectedIndex = 2;
      }
    } catch (err) {
      grid.innerHTML = `<div class="empty-state">${STP.escapeHtml(err.message)}</div>`;
    }
  }

  document.getElementById("explore-apply-btn")?.addEventListener("click", loadDestinations);
  searchInput?.addEventListener("keyup", e => { if (e.key === "Enter") loadDestinations(); });

  // Hash Table Instant Lookup
  document.getElementById("hash-lookup-btn")?.addEventListener("click", async () => {
    const name = document.getElementById("hash-lookup-input").value.trim();
    const out = document.getElementById("hash-lookup-result");
    if (!name) return;
    try {
      const res = await STP.request(`/api/destinations/lookup?name=${encodeURIComponent(name)}`);
      const d = res.destination || res;
      out.innerHTML = `
        <div class="notice-banner" style="margin-top:0.85rem;margin-bottom:0;">
          <strong>Hash Table Hit (O(1) avg):</strong> ${STP.escapeHtml(d.name)}, ${STP.escapeHtml(d.country)} — Rating ★ ${d.rating} · Est. ${STP.money(d.estimated_budget)}
          <a href="/destination?id=${d.id || d.destination_id}" class="btn btn-primary btn-sm" style="margin-left:0.75rem;">Open Details</a>
        </div>
      `;
    } catch (err) {
      out.innerHTML = `<p class="form-error" style="margin-top:0.6rem;">Hash Table Lookup: ${STP.escapeHtml(err.message)}</p>`;
    }
  });

  // Graph Route Recommender (Dijkstra / BFS / DFS)
  document.getElementById("route-find-btn")?.addEventListener("click", async () => {
    const from = fromSelect.value;
    const to = toSelect.value;
    const metric = document.getElementById("route-metric").value;
    const out = document.getElementById("route-result");

    if (!from || !to || from === to) {
      out.innerHTML = `<p class="form-error">Please choose two different destinations.</p>`;
      return;
    }

    try {
      const res = await STP.request(`/api/routes/recommend?from=${from}&to=${to}&metric=${metric}`);
      const path = res.path || res.route || res.stops || [];
      const total = res.total_cost ?? res.total_weight ?? res.total ?? "";
      out.innerHTML = `
        <div style="margin-top:1rem;">
          <span class="badge badge-purple">Graph Dijkstra Shortest Path (${STP.escapeHtml(metric)})</span>
          ${total !== "" ? `<span class="badge badge-success" style="margin-left:0.5rem;">Total: ${metric === "cost" ? STP.money(total) : total}</span>` : ""}
          <div class="route-path">
            ${path.map((stop, idx) => `
              <span class="route-node">${STP.escapeHtml(typeof stop === "string" ? stop : (stop.name || stop.destination_name || stop.id))}</span>
              ${idx < path.length - 1 ? `<span class="route-arrow">→</span>` : ""}
            `).join("")}
          </div>
        </div>
      `;
    } catch (err) {
      out.innerHTML = `<p class="form-error" style="margin-top:0.75rem;">${STP.escapeHtml(err.message)}</p>`;
    }
  });

  loadDestinations();
}

/* ==========================================================================
   6. Destination Details
   ========================================================================== */
async function initDestinationDetailsPage() {
  const params = new URLSearchParams(window.location.search);
  const id = params.get("id") || "1";
  const mount = document.getElementById("destination-detail-mount");
  const reviewsMount = document.getElementById("reviews-list");

  try {
    const data = await STP.request(`/api/destinations/${id}`);
    const d = data.destination || data;
    const img = STP.getDestinationImage(d);

    mount.innerHTML = `
      <div class="card card-elevated" style="padding:0;overflow:hidden;">
        <div class="grid-2" style="gap:0;">
          <div style="min-height:320px;background:var(--gradient-soft);">
            <img src="${img}" alt="${STP.escapeHtml(d.name)}" style="width:100%;height:100%;object-fit:cover;" ${STP.fallbackImgAttr()} />
          </div>
          <div style="padding:2rem;">
            <div style="display:flex;gap:0.5rem;flex-wrap:wrap;margin-bottom:0.8rem;">
              <span class="badge badge-purple">${STP.escapeHtml(d.category_name || d.category || "Destination")}</span>
              <span class="badge badge-blue">★ ${Number(d.rating || 4.7).toFixed(1)}</span>
              <span class="badge badge-success">Popularity ${d.popularity || 92}%</span>
            </div>
            <h1 style="font-size:2rem;font-weight:800;margin-bottom:0.35rem;">${STP.escapeHtml(d.name)}</h1>
            <p style="color:var(--muted);margin-bottom:1rem;">📍 ${STP.escapeHtml(d.country || "")}</p>
            <p style="color:var(--text-secondary);margin-bottom:1.5rem;">${STP.escapeHtml(d.description || "")}</p>
            <div style="display:flex;align-items:baseline;gap:0.5rem;margin-bottom:1.5rem;">
              <span style="font-size:1.75rem;font-weight:800;color:var(--primary);">${STP.money(d.estimated_budget || d.budget)}</span>
              <span style="color:var(--muted);font-size:0.88rem;">estimated base trip budget</span>
            </div>
            <div style="display:flex;gap:0.75rem;flex-wrap:wrap;">
              <a href="/plan-trip?destination_id=${d.id || id}" class="btn btn-primary">Plan Trip Here</a>
              <a href="/budget-calculator?destination_id=${d.id || id}" class="btn btn-secondary">Estimate Budget</a>
              <button class="btn btn-secondary" id="detail-fav-btn">♥ Save to Favorites</button>
            </div>
          </div>
        </div>
      </div>
    `;

    document.getElementById("detail-fav-btn")?.addEventListener("click", async () => {
      if (!STP.getUser()) { window.location.href = "/login"; return; }
      try {
        await STP.request("/api/favorites", { method: "POST", body: JSON.stringify({ destination_id: Number(id) }) });
        STP.toast("Saved to favorites!", "success");
      } catch (err) {
        STP.toast(err.message, "error");
      }
    });

    // Load reviews
    const reviews = STP.extractArray(data, ["reviews", "items"]);
    reviewsMount.innerHTML = reviews.length
      ? reviews.map(r => `
          <div class="card" style="margin-bottom:0.85rem;">
            <div style="display:flex;justify-content:space-between;margin-bottom:0.35rem;">
              <strong>${STP.escapeHtml(r.author_name || r.user_name || r.full_name || "Traveler")}</strong>
              <span class="badge badge-purple">★ ${r.rating}/5</span>
            </div>
            <p style="color:var(--text-secondary);font-size:0.92rem;">${STP.escapeHtml(r.comment || r.review_text || "")}</p>
          </div>
        `).join("")
      : `<p class="empty-state">No reviews yet. Be the first to review!</p>`;

    document.getElementById("review-form")?.addEventListener("submit", async (e) => {
      e.preventDefault();
      if (!STP.getUser()) { STP.toast("Please log in to post a review.", "error"); return; }
      const rating = Number(document.getElementById("review-rating").value);
      const comment = document.getElementById("review-comment").value.trim();
      try {
        await STP.request(`/api/destinations/${id}/reviews`, {
          method: "POST",
          body: JSON.stringify({ rating, comment })
        });
        STP.toast("Review posted!", "success");
        window.location.reload();
      } catch (err) {
        STP.toast(err.message, "error");
      }
    });
  } catch (err) {
    mount.innerHTML = `<div class="empty-state">${STP.escapeHtml(err.message)}</div>`;
  }
}

/* ==========================================================================
   7. Plan Your Trip
   ========================================================================== */
async function initPlanTripPage() {
  const destSelect = document.getElementById("trip-destination");
  const params = new URLSearchParams(window.location.search);
  const preselectId = params.get("destination_id");

  try {
    const data = await STP.request("/api/destinations");
    const list = STP.extractArray(data, ["destinations", "items"]);
    list.forEach(d => {
      const id = d.id || d.destination_id;
      const opt = new Option(`${d.name}, ${d.country} (${STP.money(d.estimated_budget)})`, id);
      if (preselectId && String(id) === String(preselectId)) opt.selected = true;
      destSelect.add(opt);
    });
  } catch (err) {
    STP.toast(err.message, "error");
  }

  document.getElementById("plan-trip-form")?.addEventListener("submit", async (e) => {
    e.preventDefault();
    if (!STP.getUser()) {
      STP.toast("Please log in to save a trip.", "error");
      window.location.href = "/login";
      return;
    }

    const departure_date = document.getElementById("departure-date").value;
    const return_date = document.getElementById("return-date").value;
    const errBox = document.getElementById("plan-error");
    errBox.textContent = "";

    if (!departure_date || !return_date || return_date < departure_date) {
      errBox.textContent = "Return date must be on or after the departure date.";
      return;
    }

    const payload = {
      destination_id: Number(destSelect.value),
      trip_title: document.getElementById("trip-title").value.trim(),
      departure_date,
      return_date,
      travelers: Number(document.getElementById("travelers").value),
      preferences: document.getElementById("preferences").value,
      estimated_budget: Number(document.getElementById("estimated-budget").value)
    };

    try {
      const res = await STP.request("/api/trips", {
        method: "POST",
        body: JSON.stringify(payload)
      });
      STP.toast("Trip & itinerary saved to MySQL + Linked List!", "success");
      const tripId = res.trip_id || (res.trip && res.trip.id) || "";
      window.location.href = tripId ? `/booking-confirmation?trip_id=${tripId}` : "/my-trips";
    } catch (err) {
      errBox.textContent = err.message;
    }
  });
}

/* ==========================================================================
   8. Booking Confirmation (Academic Booking Simulator + FIFO Queue)
   ========================================================================== */
async function initBookingConfirmationPage() {
  const params = new URLSearchParams(window.location.search);
  const tripIdInput = document.getElementById("booking-trip-id");
  if (params.get("trip_id") && tripIdInput) tripIdInput.value = params.get("trip_id");

  async function loadQueue() {
    const queueEl = document.getElementById("booking-queue-list");
    try {
      const res = await STP.request("/api/bookings/queue");
      const items = STP.extractArray(res, ["queue", "bookings", "items"]);
      queueEl.innerHTML = items.length
        ? items.map((b, idx) => `
            <tr>
              <td>#${idx + 1}</td>
              <td><code>${STP.escapeHtml(b.booking_code || b.booking_id || b.id)}</code></td>
              <td>Trip #${STP.escapeHtml(b.trip_id || "")}</td>
              <td>${STP.statusBadge(b.status)}</td>
            </tr>
          `).join("")
        : `<tr><td colspan="4" style="text-align:center;color:var(--muted);">FIFO Booking Queue is currently empty.</td></tr>`;
    } catch (err) {
      queueEl.innerHTML = `<tr><td colspan="4">${STP.escapeHtml(err.message)}</td></tr>`;
    }
  }

  document.getElementById("booking-submit-form")?.addEventListener("submit", async (e) => {
    e.preventDefault();
    if (!STP.getUser()) { window.location.href = "/login"; return; }
    const trip_id = Number(tripIdInput.value);
    const notes = document.getElementById("booking-notes").value.trim();
    const submitBtn = e.target.querySelector('button[type="submit"]');
    const resultEl = document.getElementById("booking-ticket-result");
    const origLabel = submitBtn ? submitBtn.textContent : "Enqueue Booking Request";
    if (submitBtn) {
      submitBtn.disabled = true;
      submitBtn.textContent = "Submitting to Queue...";
    }
    try {
      const res = await STP.request("/api/bookings", {
        method: "POST",
        body: JSON.stringify({ trip_id, notes })
      });
      const b = res.booking || res;
      const code = b.booking_code || b.booking_id || b.id;
      const posText = b.queue_position ? `Position #${b.queue_position} in queue` : "Added to FIFO queue";
      resultEl.innerHTML = `
        <div class="card card-elevated" style="border-left:5px solid #16a34a;background:#f0fdf4;margin-top:1.25rem;">
          <div style="display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:0.5rem;">
            <h3 style="color:#166534;">✓ Booking Submitted Successfully!</h3>
            ${STP.statusBadge(b.status || "Pending")}
          </div>
          <p style="margin-top:0.6rem;"><strong>Booking ID:</strong> <code>${STP.escapeHtml(code)}</code> &middot; <strong>Queue:</strong> ${STP.escapeHtml(posText)}</p>
          <p style="font-size:0.9rem;color:#166534;margin-top:0.35rem;"><strong>What happens next:</strong> Your request is waiting in the C++ FIFO BookingQueue. An Admin can confirm it from the Admin Control Center.</p>
        </div>
      `;
      resultEl.scrollIntoView({ behavior: "smooth", block: "center" });
      STP.toast(`Booking ${code} added to queue!`, "success");
      loadQueue();
    } catch (err) {
      resultEl.innerHTML = `
        <div class="card" style="border-left:5px solid #dc2626;background:#fef2f2;margin-top:1.25rem;">
          <h3 style="color:#991b1b;">Could Not Submit Booking</h3>
          <p style="margin-top:0.4rem;color:#991b1b;font-size:0.92rem;">${STP.escapeHtml(err.message)}</p>
        </div>
      `;
      resultEl.scrollIntoView({ behavior: "smooth", block: "center" });
      STP.toast(err.message, "error");
    } finally {
      if (submitBtn) {
        submitBtn.disabled = false;
        submitBtn.textContent = origLabel;
      }
    }
  });

  loadQueue();
}

/* ==========================================================================
   9. My Trips (Linked List in Memory + MySQL)
   ========================================================================== */
async function initMyTripsPage() {
  const listEl = document.getElementById("my-trips-list");
  if (!STP.getUser()) {
    listEl.innerHTML = `<div class="empty-state">Please <a href="/login" style="color:var(--primary);font-weight:700;">log in</a> to view your trips.</div>`;
    return;
  }

  let allTrips = [];
  let bookingByTrip = new Map();
  let activeFilter = "all";

  function render() {
    const filtered = activeFilter === "all"
      ? allTrips
      : allTrips.filter(t => String(t.status || "Upcoming").toLowerCase() === activeFilter);

    listEl.innerHTML = filtered.length
      ? filtered.map(t => {
          const tid = Number(t.id || t.trip_id);
          const bk = bookingByTrip.get(tid);
          const bkStatus = bk ? String(bk.booking_status || "Pending") : "";
          const bkBadge = bk
            ? `<span class="badge ${bkStatus === "Confirmed" ? "badge-success" : "badge-warning"}">${bkStatus === "Confirmed" ? "✓ Confirmed" : "⏳ Pending"} · ${STP.escapeHtml(bk.booking_code)}</span>`
            : "";
          const actionBtn = bk
            ? `<a href="/booking-confirmation?trip_id=${tid}" class="btn btn-secondary btn-sm">View Queue</a>`
            : `<a href="/booking-confirmation?trip_id=${tid}" class="btn btn-primary btn-sm">Book Trip</a>`;
          return `
            <div class="card" style="margin-bottom:1rem;">
              <div style="display:flex;justify-content:space-between;align-items:start;flex-wrap:wrap;gap:0.75rem;">
                <div>
                  <h3 style="font-size:1.15rem;">${STP.escapeHtml(t.trip_title || t.destination_name || `Trip #${tid}`)}</h3>
                  <p style="color:var(--muted);font-size:0.88rem;">
                    📅 ${STP.escapeHtml(t.departure_date || "")} → ${STP.escapeHtml(t.return_date || "")}
                    &middot; 👥 ${t.travelers || 1} travelers
                    &middot; 💰 ${STP.money(t.estimated_budget)}
                  </p>
                </div>
                <div style="display:flex;gap:0.5rem;align-items:center;flex-wrap:wrap;">
                  ${bkBadge || STP.statusBadge(t.status || "Upcoming")}
                  ${actionBtn}
                </div>
              </div>
            </div>
          `;
        }).join("")
      : `<div class="empty-state">No trips found in this category. <a href="/plan-trip" class="btn btn-primary btn-sm" style="margin-left:0.5rem;">Plan a Trip</a></div>`;
  }

  document.querySelectorAll("[data-trip-filter]").forEach(btn => {
    btn.addEventListener("click", () => {
      document.querySelectorAll("[data-trip-filter]").forEach(b => b.classList.remove("active"));
      btn.classList.add("active");
      activeFilter = btn.dataset.tripFilter;
      render();
    });
  });

  try {
    const [tripsRes, bkRes] = await Promise.allSettled([
      STP.request("/api/trips"),
      STP.request("/api/bookings")
    ]);
    if (bkRes.status === "fulfilled") {
      const bookings = STP.extractArray(bkRes.value, ["bookings"]);
      bookings.forEach(b => {
        if (String(b.booking_status).toLowerCase() !== "cancelled") {
          bookingByTrip.set(Number(b.trip_id), b);
        }
      });
    }
    if (tripsRes.status === "fulfilled") {
      allTrips = STP.extractArray(tripsRes.value, ["trips", "items"]);
      render();
    } else {
      throw tripsRes.reason;
    }
  } catch (err) {
    listEl.innerHTML = `<div class="empty-state">${STP.escapeHtml(err.message)}</div>`;
  }
}

/* ==========================================================================
   10. Favorites
   ========================================================================== */
async function initFavoritesPage() {
  const grid = document.getElementById("favorites-grid");
  if (!STP.getUser()) {
    grid.innerHTML = `<div class="empty-state">Please <a href="/login" style="color:var(--primary);font-weight:700;">log in</a> to manage favorites.</div>`;
    return;
  }

  try {
    const data = await STP.request("/api/favorites");
    const list = STP.extractArray(data, ["favorites", "destinations", "items"]);
    const favIds = new Set(list.map(d => Number(d.destination_id || d.id)));
    grid.innerHTML = list.length
      ? list.map(d => renderDestinationCard(d, favIds)).join("")
      : `<div class="empty-state">You haven't saved any favorites yet. <a href="/explore" class="btn btn-primary btn-sm" style="margin-left:0.5rem;">Explore Destinations</a></div>`;
    bindFavoriteButtons(grid, favIds);
  } catch (err) {
    grid.innerHTML = `<div class="empty-state">${STP.escapeHtml(err.message)}</div>`;
  }
}

/* ==========================================================================
   11. User Profile
   ========================================================================== */
async function initProfilePage() {
  if (!STP.getUser()) { window.location.href = "/login"; return; }

  try {
    const res = await STP.request("/api/profile");
    const u = res.user || res;
    document.getElementById("prof-name").value = u.full_name || u.name || "";
    document.getElementById("prof-email").value = u.email || "";
    document.getElementById("prof-phone").value = u.phone || "";
    document.getElementById("prof-role").textContent = String(u.role || "customer").toUpperCase();
  } catch (err) {
    STP.toast(err.message, "error");
  }

  document.getElementById("profile-form")?.addEventListener("submit", async (e) => {
    e.preventDefault();
    const full_name = document.getElementById("prof-name").value.trim();
    const phone = document.getElementById("prof-phone").value.trim();
    try {
      const res = await STP.request("/api/profile", {
        method: "PUT",
        body: JSON.stringify({ full_name, phone })
      });
      const updated = res.user || { ...STP.getUser(), full_name, phone };
      STP.setSession(STP.getToken(), updated);
      STP.toast("Profile updated!", "success");
    } catch (err) {
      STP.toast(err.message, "error");
    }
  });
}

/* ==========================================================================
   12. Budget Calculator
   ========================================================================== */
async function initBudgetPage() {
  const form = document.getElementById("budget-form");
  const breakdownEl = document.getElementById("budget-breakdown");

  function renderBreakdown(items, travelers) {
    const total = items.reduce((sum, i) => sum + i.value, 0);
    const perPerson = travelers > 0 ? total / travelers : total;

    document.getElementById("budget-total").textContent = STP.money(total);
    document.getElementById("budget-per-person").textContent = `${STP.money(perPerson)} / traveler`;

    breakdownEl.innerHTML = items.map(i => {
      const pct = total > 0 ? Math.round((i.value / total) * 100) : 0;
      return `
        <div class="budget-bar-row">
          <div class="budget-bar-label">
            <span>${i.label}</span>
            <span>${STP.money(i.value)} (${pct}%)</span>
          </div>
          <div class="budget-track">
            <div class="budget-fill" style="width:${pct}%"></div>
          </div>
        </div>
      `;
    }).join("");
  }

  function calculate() {
    const travelers = Math.max(1, Number(document.getElementById("b-travelers").value || 1));
    const items = [
      { label: "Transportation", value: Number(document.getElementById("b-transport").value || 0) },
      { label: "Accommodation", value: Number(document.getElementById("b-accommodation").value || 0) },
      { label: "Food & Dining", value: Number(document.getElementById("b-food").value || 0) },
      { label: "Activities & Tours", value: Number(document.getElementById("b-activities").value || 0) },
      { label: "Other Expenses", value: Number(document.getElementById("b-other").value || 0) }
    ];
    renderBreakdown(items, travelers);
  }

  form?.addEventListener("input", calculate);
  form?.addEventListener("submit", async (e) => {
    e.preventDefault();
    calculate();
    try {
      await STP.request("/api/budget/calculate", {
        method: "POST",
        body: JSON.stringify({
          travelers: Number(document.getElementById("b-travelers").value || 1),
          days: Number(document.getElementById("b-days").value || 5),
          other_expenses: Number(document.getElementById("b-other").value || 0)
        })
      });
      STP.toast("Budget verified with C++ backend!", "success");
    } catch {
      STP.toast("Calculated local cost breakdown.", "info");
    }
  });

  calculate();
}

/* ==========================================================================
   13. Trip History & Action Stack
   ========================================================================== */
async function initTripHistoryPage() {
  const stackEl = document.getElementById("stack-history-list");
  const bookingEl = document.getElementById("booking-history-rows");

  if (!STP.getUser()) {
    stackEl.innerHTML = `<p class="empty-state">Please log in to view your action stack and booking history.</p>`;
    return;
  }

  async function loadHistory() {
    try {
      const [stackRes, bookingsRes] = await Promise.allSettled([
        STP.request("/api/actions/history"),
        STP.request("/api/bookings")
      ]);

      if (stackRes.status === "fulfilled") {
        const actions = STP.extractArray(stackRes.value, ["history", "actions", "stack"]);
        stackEl.innerHTML = actions.length
          ? actions.map((a, i) => `
              <div style="display:flex;justify-content:space-between;padding:0.75rem;border-bottom:1px solid var(--border);">
                <span><span class="badge badge-purple">TOP - ${i}</span> <strong>${STP.escapeHtml(a.action_type || a.type || "Action")}</strong>: ${STP.escapeHtml(a.description || a.details || "")}</span>
                <span style="color:var(--muted);font-size:0.82rem;">${STP.escapeHtml(a.timestamp || "")}</span>
              </div>
            `).join("")
          : `<p class="empty-state">Action Stack is empty.</p>`;
      }

      if (bookingsRes.status === "fulfilled") {
        const bookings = STP.extractArray(bookingsRes.value, ["bookings", "items"]);
        bookingEl.innerHTML = bookings.length
          ? bookings.map(b => `
              <tr>
                <td><code>${STP.escapeHtml(b.booking_code || b.id)}</code></td>
                <td>${STP.escapeHtml(b.destination_name || `Trip #${b.trip_id}`)}</td>
                <td>${STP.statusBadge(b.status)}</td>
                <td>${STP.escapeHtml(b.created_at || b.booking_date || "")}</td>
              </tr>
            `).join("")
          : `<tr><td colspan="4" style="text-align:center;color:var(--muted);">No booking history yet.</td></tr>`;
      }
    } catch (err) {
      STP.toast(err.message, "error");
    }
  }

  document.getElementById("stack-pop-btn")?.addEventListener("click", async () => {
    try {
      await STP.request("/api/actions/pop", { method: "POST" });
      STP.toast("Popped top action from C++ LIFO Stack.", "success");
      loadHistory();
    } catch (err) {
      STP.toast(err.message, "error");
    }
  });

  loadHistory();
}

/* ==========================================================================
   14. Admin Dashboard
   ========================================================================== */
async function initAdminPage() {
  if (!STP.isAdmin()) {
    document.getElementById("admin-root").innerHTML = `
      <div class="card empty-state">
        <h2>Admin Access Required</h2>
        <p style="margin:0.75rem 0 1.25rem;">Please log in with an Admin account to access the Admin Dashboard.</p>
        <a href="/login" class="btn btn-primary">Go to Login</a>
      </div>
    `;
    return;
  }

  let currentBookingFilter = "all";

  // Tab switching
  document.querySelectorAll("[data-admin-tab]").forEach(btn => {
    btn.addEventListener("click", () => {
      document.querySelectorAll("[data-admin-tab]").forEach(b => b.classList.remove("active"));
      document.querySelectorAll(".admin-panel").forEach(p => p.style.display = "none");
      btn.classList.add("active");
      document.getElementById(`panel-${btn.dataset.adminTab}`).style.display =
        btn.dataset.adminTab === "destinations" || btn.dataset.adminTab === "reports" ? "grid" : "block";
    });
  });

  // Booking status filter buttons
  document.querySelectorAll(".adm-bk-filter").forEach(btn => {
    btn.addEventListener("click", () => {
      document.querySelectorAll(".adm-bk-filter").forEach(b => b.classList.remove("active", "btn-primary"));
      btn.classList.add("active", "btn-primary");
      currentBookingFilter = btn.dataset.status || "all";
      loadAdminBookings();
    });
  });

  async function loadCategories() {
    const sel = document.getElementById("ad-category");
    if (!sel) return;
    try {
      const data = await STP.request("/api/categories");
      const cats = STP.extractArray(data, ["categories", "items"]);
      if (cats.length) {
        sel.innerHTML = cats.map(c =>
          `<option value="${c.category_id || c.id}">${STP.escapeHtml(c.category_name || c.name)}</option>`
        ).join("");
      }
    } catch { /* ignore */ }
  }

  async function loadAdminBookings() {
    const tbody = document.getElementById("adm-booking-rows");
    if (!tbody) return;
    try {
      const data = await STP.request(`/api/admin/bookings?status=${encodeURIComponent(currentBookingFilter)}`);
      const bookings = STP.extractArray(data, ["bookings"]);
      tbody.innerHTML = bookings.length
        ? bookings.map(b => {
            const st = String(b.booking_status || "Pending");
            const badgeClass = st === "Confirmed" ? "badge-success" : (st === "Cancelled" ? "badge-danger" : "badge-warning");
            return `
              <tr>
                <td><strong>${STP.escapeHtml(b.booking_code)}</strong></td>
                <td>${STP.escapeHtml(b.customer_name)}<br><small style="color:var(--muted);">${STP.escapeHtml(b.email)}</small></td>
                <td>${STP.escapeHtml(b.destination_name)}<br><small style="color:var(--muted);">${STP.escapeHtml(b.trip_title)}</small></td>
                <td>${STP.escapeHtml(b.departure_date)} → ${STP.escapeHtml(b.return_date)}</td>
                <td>${STP.money(b.total_estimated_cost)}</td>
                <td>${b.queue_position ? `#${b.queue_position}` : "-"}</td>
                <td><span class="badge ${badgeClass}">${STP.escapeHtml(st)}</span></td>
                <td style="white-space:nowrap;">
                  ${st !== "Confirmed" ? `<button class="btn btn-primary btn-sm" onclick="setAdminBookingStatus(${b.booking_id}, 'Confirmed')">Confirm</button>` : ""}
                  ${st !== "Cancelled" ? `<button class="btn btn-danger btn-sm" onclick="setAdminBookingStatus(${b.booking_id}, 'Cancelled')">Cancel</button>` : ""}
                </td>
              </tr>
            `;
          }).join("")
        : `<tr><td colspan="8" style="text-align:center;color:var(--muted);">No bookings found for this filter.</td></tr>`;
    } catch (err) {
      tbody.innerHTML = `<tr><td colspan="8" style="text-align:center;color:var(--danger);">${STP.escapeHtml(err.message)}</td></tr>`;
    }
  }

  async function refreshAdmin() {
    try {
      const [repRes, destRes, dsRes, custRes] = await Promise.allSettled([
        STP.request("/api/admin/reports"),
        STP.request("/api/destinations"),
        STP.request("/api/ds/inspect"),
        STP.request("/api/admin/customers")
      ]);

      if (custRes.status === "fulfilled") {
        const custs = STP.extractArray(custRes.value, ["customers"]);
        document.getElementById("adm-users").textContent = custs.length;
        const custBody = document.getElementById("adm-customer-rows");
        if (custBody) {
          custBody.innerHTML = custs.length
            ? custs.map(u => `
                <tr>
                  <td>#${u.user_id}</td>
                  <td><strong>${STP.escapeHtml(u.full_name)}</strong></td>
                  <td>${STP.escapeHtml(u.email)}</td>
                  <td>${STP.escapeHtml([u.city, u.country].filter(Boolean).join(", ") || "-")}</td>
                  <td>${u.trip_count ?? 0}</td>
                  <td>${u.booking_count ?? 0}</td>
                  <td><span class="badge ${u.is_active ? "badge-success" : "badge-danger"}">${u.is_active ? "Active" : "Inactive"}</span></td>
                </tr>
              `).join("")
            : `<tr><td colspan="7" style="text-align:center;color:var(--muted);">No customers found.</td></tr>`;
        }
      }

      if (destRes.status === "fulfilled") {
        const dests = STP.extractArray(destRes.value, ["destinations", "items"]);
        document.getElementById("adm-dests").textContent = dests.length;
        document.getElementById("adm-dest-rows").innerHTML = dests.map(d => `
          <tr>
            <td>#${d.id || d.destination_id}</td>
            <td><strong>${STP.escapeHtml(d.name)}</strong>, ${STP.escapeHtml(d.country)}</td>
            <td><span class="badge badge-purple">${STP.escapeHtml(d.category_name || "Travel")}</span></td>
            <td>★ ${d.rating}</td>
            <td>${STP.money(d.estimated_budget)}</td>
            <td>
              <button class="btn btn-danger btn-sm" onclick="deleteAdminDestination(${d.id || d.destination_id})">Delete</button>
            </td>
          </tr>
        `).join("");
      }

      if (repRes.status === "fulfilled") {
        const summary = STP.extractArray(repRes.value, ["status_summary"]);
        const topDests = STP.extractArray(repRes.value, ["top_destinations"]);
        const totalB = summary.reduce((sum, s) => sum + Number(s.total_count || 0), 0);
        const pendingRow = summary.find(s => String(s.booking_status).toLowerCase() === "pending");
        document.getElementById("adm-bookings").textContent = totalB;
        document.getElementById("adm-pending").textContent = pendingRow ? pendingRow.total_count : 0;

        const statusBody = document.getElementById("adm-report-status");
        if (statusBody) {
          statusBody.innerHTML = summary.length
            ? summary.map(s => `
                <tr>
                  <td><strong>${STP.escapeHtml(s.booking_status)}</strong></td>
                  <td>${s.total_count}</td>
                  <td>${STP.money(s.total_value)}</td>
                </tr>
              `).join("")
            : `<tr><td colspan="3" style="color:var(--muted);">No booking data yet.</td></tr>`;
        }

        const topBody = document.getElementById("adm-report-top");
        if (topBody) {
          topBody.innerHTML = topDests.length
            ? topDests.map(t => `
                <tr>
                  <td><strong>${STP.escapeHtml(t.name)}</strong>, ${STP.escapeHtml(t.country)}</td>
                  <td>${t.bookings_count}</td>
                  <td>${t.popularity}%</td>
                  <td>${STP.money(t.projected_total)}</td>
                </tr>
              `).join("")
            : `<tr><td colspan="4" style="color:var(--muted);">No destination bookings yet.</td></tr>`;
        }
      }

      if (dsRes.status === "fulfilled") {
        const ds = dsRes.value;
        document.getElementById("ds-graph").textContent = ds.graph || "No graph data.";
        document.getElementById("ds-hash").textContent = ds.hash_table || "No hash table data.";
        document.getElementById("ds-queue").textContent = ds.queue || "Queue is empty.";
        document.getElementById("ds-stack").textContent = ds.stack || "Stack is empty.";
        document.getElementById("ds-list").textContent = ds.linked_list || "Linked list is empty.";
      }

      await loadAdminBookings();
    } catch (err) {
      STP.toast(err.message, "error");
    }
  }

  window.setAdminBookingStatus = async (bookingId, status) => {
    try {
      await STP.request(`/api/admin/bookings/${bookingId}/status`, {
        method: "PUT",
        body: JSON.stringify({ status })
      });
      STP.toast(`Booking marked as ${status}.`, "success");
      refreshAdmin();
    } catch (err) {
      STP.toast(err.message, "error");
    }
  };

  window.deleteAdminDestination = async (id) => {
    if (!confirm(`Delete destination #${id} from MySQL?`)) return;
    try {
      await STP.request(`/api/admin/destinations/${id}`, { method: "DELETE" });
      STP.toast("Destination deleted.", "success");
      refreshAdmin();
    } catch (err) {
      STP.toast(err.message, "error");
    }
  };

  document.getElementById("admin-add-dest-form")?.addEventListener("submit", async (e) => {
    e.preventDefault();
    const payload = {
      name: document.getElementById("ad-name").value.trim(),
      country: document.getElementById("ad-country").value.trim(),
      category_id: Number(document.getElementById("ad-category").value || 1),
      rating: Number(document.getElementById("ad-rating").value || 4.6),
      estimated_budget: Number(document.getElementById("ad-budget").value || 1200),
      description: document.getElementById("ad-desc").value.trim(),
      image_path: "/static/images/paris.jpg"
    };
    try {
      await STP.request("/api/admin/destinations", {
        method: "POST",
        body: JSON.stringify(payload)
      });
      STP.toast("Destination added to MySQL!", "success");
      e.target.reset();
      refreshAdmin();
    } catch (err) {
      STP.toast(err.message, "error");
    }
  });

  document.getElementById("admin-process-queue-btn")?.addEventListener("click", async () => {
    try {
      const res = await STP.request("/api/admin/bookings/process-next", { method: "POST" });
      const code = res.processed_booking?.booking_code || "";
      STP.toast(`Confirmed ${code || "next booking"} from FIFO Queue!`, "success");
      refreshAdmin();
    } catch (err) {
      STP.toast(err.message, "error");
    }
  });

  loadCategories();
  refreshAdmin();
}
