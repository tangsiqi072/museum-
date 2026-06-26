const exhibits = [
  {
    id: "palace",
    name: "故宫文物展",
    hall: "一层 A 展厅",
    type: "免费",
    theme: "历史文物",
    date: "2026-06-08",
    time: "09:00-17:00",
    tickets: 86,
    total: 120,
    intro: "精选宫廷器物、书画与古代生活器具，展示传统文化之美。",
  },
  {
    id: "dinosaur",
    name: "恐龙化石展",
    hall: "二层 B 展厅",
    type: "免费",
    theme: "自然科学",
    date: "2026-06-10",
    time: "09:30-16:30",
    tickets: 64,
    total: 100,
    intro: "通过大型骨架复原、化石标本和互动模型介绍古生物演化。",
  },
  {
    id: "space",
    name: "航天科技展",
    hall: "三层 C 展厅",
    type: "免费",
    theme: "现代科技",
    date: "2026-06-12",
    time: "10:00-17:00",
    tickets: 102,
    total: 140,
    intro: "展示火箭模型、卫星应用与中国航天发展历程。",
  },
  {
    id: "silk",
    name: "丝路回响特展",
    hall: "四层 D 展厅",
    type: "预约",
    theme: "文明交流",
    date: "2026-06-15",
    time: "09:00-17:00",
    tickets: 47,
    total: 90,
    intro: "以商旅、乐舞、器物为线索讲述丝绸之路上的文化交流。",
  },
];

const storageKey = "museum_official_style_orders";
let currentView = "home";
let selectedExhibitId = exhibits[0].id;
let isAnimating = false;

const hasGsap = () => Boolean(window.gsap);
const exhibitList = document.querySelector("#exhibitList");
const featuredExhibit = document.querySelector("#featuredExhibit");
const exhibitSelect = document.querySelector("#exhibitSelect");
const visitDate = document.querySelector("#visitDate");
const bookingForm = document.querySelector("#bookingForm");
const totalTickets = document.querySelector("#totalTickets");
const orderCount = document.querySelector("#orderCount");
const ticketMuseum = document.querySelector("#ticketMuseum");
const ticketInfo = document.querySelector("#ticketInfo");
const ticketCode = document.querySelector("#ticketCode");
const ordersList = document.querySelector("#ordersList");

function getOrders() {
  return JSON.parse(localStorage.getItem(storageKey) || "[]");
}

function saveOrders(orders) {
  localStorage.setItem(storageKey, JSON.stringify(orders));
  renderOrders();
}

function dateToday() {
  const date = new Date();
  return `${date.getFullYear()}-${String(date.getMonth() + 1).padStart(2, "0")}-${String(date.getDate()).padStart(2, "0")}`;
}

function updateStats() {
  totalTickets.textContent = exhibits.reduce((sum, exhibit) => sum + exhibit.tickets, 0);
  orderCount.textContent = getOrders().length;
}

function switchView(nextView) {
  if (isAnimating || nextView === currentView) return;
  const current = document.querySelector(`#${currentView}View`);
  const next = document.querySelector(`#${nextView}View`);
  if (!next) return;

  isAnimating = true;
  document.querySelectorAll("[data-view]").forEach((item) => {
    item.classList.toggle("active", item.dataset.view === nextView);
  });

  if (!hasGsap()) {
    current.classList.remove("active");
    next.classList.add("active");
    currentView = nextView;
    isAnimating = false;
    return;
  }

  const tl = gsap.timeline({
    defaults: { duration: 0.42, ease: "power3.inOut" },
    onComplete: () => {
      currentView = nextView;
      isAnimating = false;
    },
  });

  tl.to(current, { autoAlpha: 0, y: 18 })
    .set(current, { display: "none" })
    .set(next, { display: "grid", autoAlpha: 0, y: -18 })
    .add(() => {
      current.classList.remove("active");
      next.classList.add("active");
    })
    .to(next, { autoAlpha: 1, y: 0 })
    .from(next.querySelectorAll(".page-title, .home-hero, .home-side > *, .quick-entries, .featured-exhibit, .exhibit-item, .guide-grid article, .booking-form-panel, .ticket-panel, .news-grid article, .team-grid article, .record-panel"), {
      autoAlpha: 0,
      y: 22,
      stagger: 0.05,
      duration: 0.42,
      ease: "power2.out",
    }, "-=0.15");
}

function renderExhibitions() {
  exhibitList.innerHTML = exhibits
    .map((item) => `
      <article class="exhibit-item" data-exhibit="${item.id}">
        <h3>${item.name}</h3>
        <span>开馆时间：${item.time}　展览地点：${item.hall}</span>
        <span>展览类型：${item.type}　余票：${item.tickets}/${item.total}</span>
      </article>
    `)
    .join("");

  exhibitSelect.innerHTML = exhibits
    .map((item) => `<option value="${item.id}">${item.name} · ${item.hall}</option>`)
    .join("");

  selectExhibit(selectedExhibitId);
}

function selectExhibit(id) {
  const item = exhibits.find((exhibit) => exhibit.id === id) || exhibits[0];
  selectedExhibitId = item.id;
  exhibitSelect.value = item.id;
  visitDate.value = item.date;
  ticketMuseum.textContent = item.name;
  ticketInfo.textContent = `${item.hall} · ${item.date} · ${item.time}`;

  featuredExhibit.innerHTML = `
    <div>
      <p>${item.theme}</p>
      <h3>${item.name}</h3>
      <p>${item.intro}</p>
      <dl>
        <div><dt>开馆时间</dt><dd>${item.time}</dd></div>
        <div><dt>展览地点</dt><dd>${item.hall}</dd></div>
        <div><dt>展览类型</dt><dd>${item.type}</dd></div>
        <div><dt>剩余票数</dt><dd>${item.tickets}/${item.total}</dd></div>
      </dl>
      <button type="button" data-view="booking">预约该展览</button>
    </div>
  `;

  if (hasGsap()) {
    gsap.fromTo(featuredExhibit, { autoAlpha: 0.7, x: -18 }, { autoAlpha: 1, x: 0, duration: 0.35, ease: "power2.out" });
  }
}

function renderOrders() {
  const orders = getOrders();
  orderCount.textContent = orders.length;

  if (orders.length === 0) {
    ordersList.innerHTML = `<div class="empty-state">暂无预约记录，提交预约后会显示在这里。</div>`;
    return;
  }

  ordersList.innerHTML = orders
    .map((order) => `
      <article class="order-card">
        <div>
          <h3>${order.museum}</h3>
          <p>${order.name} · ${order.people} 人 · ${order.date} ${order.slot}</p>
          <p>预约码：${order.code} · 手机尾号：${order.phone.slice(-4)}</p>
        </div>
        <span class="order-status">待入馆</span>
      </article>
    `)
    .join("");
}

document.addEventListener("click", (event) => {
  const viewButton = event.target.closest("[data-view]");
  const exhibitItem = event.target.closest("[data-exhibit]");

  if (viewButton) {
    switchView(viewButton.dataset.view);
  }

  if (exhibitItem) {
    selectExhibit(exhibitItem.dataset.exhibit);
  }
});

exhibitSelect.addEventListener("change", () => selectExhibit(exhibitSelect.value));

bookingForm.addEventListener("submit", (event) => {
  event.preventDefault();
  const exhibit = exhibits.find((item) => item.id === exhibitSelect.value);
  const name = document.querySelector("#visitorName").value.trim();
  const phone = document.querySelector("#phoneNumber").value.trim();
  const people = Number(document.querySelector("#peopleCount").value);
  const slot = document.querySelector("#timeSlot").value;

  if (!/^1\d{10}$/.test(phone)) {
    alert("请输入正确的 11 位手机号码。");
    return;
  }

  if (people < 1 || people > 5) {
    alert("单次预约人数需要在 1 到 5 人之间。");
    return;
  }

  if (people > exhibit.tickets) {
    alert("该展览余票不足，请减少预约人数。");
    return;
  }

  exhibit.tickets -= people;
  const code = `MS-${Date.now().toString().slice(-6)}`;
  const order = {
    museum: exhibit.name,
    name,
    phone,
    people,
    date: visitDate.value,
    slot,
    code,
  };

  ticketMuseum.textContent = exhibit.name;
  ticketInfo.textContent = `${name} · ${people} 人 · ${visitDate.value} ${slot}`;
  ticketCode.textContent = code;
  saveOrders([order, ...getOrders()]);
  renderExhibitions();
  updateStats();

  if (hasGsap()) {
    gsap.fromTo(".ticket-panel", { scale: 0.96 }, { scale: 1, duration: 0.45, ease: "back.out(1.8)" });
    gsap.fromTo("#ticketCode", { autoAlpha: 0, y: 16 }, { autoAlpha: 1, y: 0, duration: 0.35 });
  }
});

document.querySelector("#clearOrders").addEventListener("click", () => {
  if (confirm("确定清空所有预约记录吗？")) {
    saveOrders([]);
    updateStats();
  }
});

window.addEventListener("load", () => {
  if (hasGsap()) {
    gsap.set(".view:not(.active)", { display: "none", autoAlpha: 0 });
    gsap.from(".site-header", { y: -30, autoAlpha: 0, duration: 0.55, ease: "power2.out" });
    gsap.from(".home-hero, .home-side > *, .quick-entries", { y: 28, autoAlpha: 0, stagger: 0.08, duration: 0.58, ease: "power2.out" });
    gsap.to(".home-hero img", { scale: 1.08, duration: 8, repeat: -1, yoyo: true, ease: "sine.inOut" });
  }
});

visitDate.value = dateToday();
renderExhibitions();
renderOrders();
updateStats();
