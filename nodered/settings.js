/**
 * settings.js — contoh konfigurasi Node-RED untuk HEMS
 * Salin isi yang relevan ke settings.js Node-RED-mu (atau pakai volume /data/settings.js).
 * Acuan: docs/claude-rule/06 §5 (editor wajib login)
 */
module.exports = {
    uiPort: process.env.PORT || 1880,

    // ---- WAJIB: login editor ----
    // Hash dibuat dengan:  node-red-admin hash-pw
    // Simpan HANYA di environment (HEMS_ADMIN_HASH), jangan di berkas ini.
    adminAuth: {
        type: "credentials",
        users: [{
            username: "admin",
            password: process.env.HEMS_ADMIN_HASH || "",
            permissions: "*"
        }],
        // contoh user baca-saja untuk Pak Simon (opsional):
        // {
        //   username: "pak_simon",
        //   password: "<hash>",
        //   permissions: "read"
        // }
    },

    // ---- keamanan dasar ----
    httpNodeAuth: { user: "viewer", pass: process.env.HEMS_VIEWER_PASS || "ganti_password" },
    functionExternalModules: false,
    functionGlobalContext: {},

    // ---- batas sumber daya (VPS kecil) ----
    logging: { console: { level: "info", metrics: false, audit: false } },
    editorTheme: { projects: { enabled: false } },

    // ---- dashboard ----
    ui: { path: "ui" }
};
