// Shared Frontend Core for Smart Travel & Trip Planner

const STP = {
  getToken() {
    return localStorage.getItem('stp_token') || '';
  },

  setSession(token, user) {
    if (token) localStorage.setItem('stp_token', token);
    if (user) localStorage.setItem('stp_user', JSON.stringify(user));
  },

  clearSession() {
    localStorage.removeItem('stp_token');
    localStorage.removeItem('stp_user');
  },

  getCachedUser() {
    try {
      const raw = localStorage.getItem('stp_user');
      return raw ? JSON.parse(raw) : null;
    } catch {
      return null;
    }
  },

  async api(url, options = {}) {
    const headers = Object.assign({ 'Content-Type': 'application/json' }, options.headers || {});
    const token = this.getToken();
    if (token) {
      headers['Authorization'] = `Bearer ${token}`;
    }

    const response = await fetch(url, {
      ...options,
      headers,
      credentials: 'same-origin'
    });

    let data = {};
    try {
      data = await response.json();
    } catch {
      data = { success: false, error: `HTTP ${response.status}` };
    }

    if (!response.ok || data.success === false) {
      const err = new Error(data.error || `Request failed (${response.status})`);
      err.status = response.status;
      err.data = data;
      throw err;
    }
    return data;
  },

  async requireAuth(requiredRole = null) {
    try {
      const res = await this.api('/api/auth/me');
      this.setSession(this.getToken(), res.user);
      if (requiredRole && res.user.role !== requiredRole) {
        this.toast('Access denied: Admin privileges required.', 'error');
        setTimeout(() => { window.location.href = '/dashboard'; }, 900);
        return null;
      }
      return res.user;
    } catch {
      this.clearSession();
      window.location.href = '/login';
      return null;
    }
  },

  async logout() {
    try {
      await this.api('/api/auth/logout', { method: 'POST' });
    } catch { /* ignore */ }
    this.clearSession();
    window.location.href = '/login';
  },

  renderNavbar(activePage, user) {
    const host = document.getElementById('navbar-root');
    if (!host) return;

    const isAdmin = user && user.role === 'admin';
    const links = [
      { id: 'dashboard',  href: '/dashboard',         label: 'Home' },
      { id: 'explore',    href: '/explore',           label: 'Explore' },
      { id: 'plan-trip',  href: '/plan-trip',         label: 'Plan Trip' },
      { id: 'my-trips',   href: '/my-trips',          label: 'My Trips' },
      { id: 'favorites',  href: '/favorites',         label: 'Favorites' },
      { id: 'budget',     href: '/budget-calculator', label: 'Budget' },
      { id: 'history',    href: '/trip-history',      label: 'History & DS' },
      { id: 'profile',    href: '/profile',           label: 'Profile' }
    ];
    if (isAdmin) {
      links.push({ id: 'admin', href: '/admin', label: 'Admin' });
    }

    const navHtml = links.map(l =>
      `<a href="${l.href}" class="nav-link ${activePage === l.id ? 'active' : ''}">${l.label}</a>`
    ).join('');

    const userPill = user
      ? `<span class="nav-user-pill">${this.esc(user.full_name)} <span class="badge badge-info">${this.esc(user.role)}</span></span>
         <button class="btn btn-outline btn-sm" id="btn-logout">Logout</button>`
      : `<a href="/login" class="btn btn-outline btn-sm">Login</a>
         <a href="/register" class="btn btn-primary btn-sm">Register</a>`;

    host.innerHTML = `
      <header class="navbar">
        <div class="navbar-inner">
          <a href="${user ? '/dashboard' : '/'}" class="brand">
            <span class="brand-badge">✈</span>
            <span>SmartTravel</span>
          </a>
          <button class="nav-toggle" id="nav-toggle-btn" aria-label="Menu">☰</button>
          <nav class="nav-links" id="nav-links-menu">${navHtml}</nav>
          <div class="nav-actions">${userPill}</div>
        </div>
      </header>
    `;

    const toggle = document.getElementById('nav-toggle-btn');
    const menu = document.getElementById('nav-links-menu');
    if (toggle && menu) {
      toggle.addEventListener('click', () => menu.classList.toggle('open'));
    }

    const logoutBtn = document.getElementById('btn-logout');
    if (logoutBtn) {
      logoutBtn.addEventListener('click', () => this.logout());
    }
  },

  esc(value) {
    if (value === null || value === undefined) return '';
    return String(value)
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;')
      .replace(/'/g, '&#39;');
  },

  money(num) {
    const val = Number(num || 0);
    return '$' + val.toLocaleString('en-US', { minimumFractionDigits: 2, maximumFractionDigits: 2 });
  },

  statusBadge(status) {
    const s = String(status || '').toLowerCase();
    return `<span class="badge badge-${this.esc(s)}">${this.esc(status)}</span>`;
  },

  toast(message, type = 'info') {
    let box = document.getElementById('stp-toast-box');
    if (!box) {
      box = document.createElement('div');
      box.id = 'stp-toast-box';
      document.body.appendChild(box);
    }
    const el = document.createElement('div');
    el.className = `toast toast-${type}`;
    el.textContent = message;
    box.appendChild(el);
    setTimeout(() => { el.remove(); }, 3400);
  }
};
