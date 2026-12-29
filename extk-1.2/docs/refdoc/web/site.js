"use strict";

const menu = document.querySelector(".menu");
const side = document.querySelector(".side");
const shade = document.querySelector(".shade");
const mobile = matchMedia("(max-width: 849px)");
const toc = document.querySelector(".toc");
const input = document.querySelector(".search input");
const tree = document.querySelector(".tree");
const current = tree.querySelector('[aria-current="page"]');
const language = document.querySelector(".lang a");
const translation = language.getAttribute("href");
const ko = document.documentElement.lang === "ko";
document.documentElement.classList.add("enhanced");
input.closest(".search").hidden = false;

function revealCurrent() {
  const item = tree.querySelector('[aria-current="location"]') || current;
  const rect = item.getBoundingClientRect();
  if (rect.top < input.getBoundingClientRect().bottom || rect.bottom > innerHeight) {
    const top = side.getBoundingClientRect().top;
    const parent = current.getBoundingClientRect().top;
    const first = rect.bottom - parent < side.clientHeight - 110 ? parent : rect.top;
    side.scrollTop += first - top - 87;
  }
}

function showMenu(open) {
  menu.setAttribute("aria-expanded", String(open));
  document.body.classList.toggle("nav-open", open);
  shade.hidden = !open;
  document.querySelector("main").inert = open;
  if (open) {
    toc.open = false;
    revealCurrent();
  }
}

menu.addEventListener("click", () => showMenu(shade.hidden));
shade.addEventListener("click", () => showMenu(false));
mobile.addEventListener("change", () => showMenu(false));
side.addEventListener("click", event => {
  if (event.target.closest("a")) showMenu(false);
});
document.addEventListener("click", event => {
  if (!toc.contains(event.target) || event.target.closest("a")) toc.open = false;
});

// Search page names, including the app and chapter number, and their section headings.
const items = Array.from(tree.querySelectorAll(".item"), item => {
  const link = item.firstElementChild;
  const children = item.querySelector(".children");
  return {item, children, expanded: !children.hidden, name: (link.getAttribute("aria-label") || link.lastElementChild.textContent).toLowerCase()};
});

function filter() {
  const query = input.value.trim().toLowerCase();
  for (const {item, children, expanded, name} of items) {
    const match = name.includes(query);
    let found = false;
    for (const member of children.children) {
      member.hidden = !match && !member.textContent.toLowerCase().includes(query);
      if (!member.hidden) found = true;
    }
    item.hidden = !match && !found;
    children.hidden = query ? match && !expanded : !expanded;
  }
  for (const group of tree.querySelectorAll("section")) {
    group.hidden = !group.querySelector(".item:not([hidden])");
  }
  tree.querySelector(".empty").hidden = !!tree.querySelector("section:not([hidden])");
  side.scrollTop = 0;
  if (!query) revealCurrent();
}

input.addEventListener("input", filter);
document.addEventListener("keydown", event => {
  if (event.isComposing || event.altKey || event.ctrlKey || event.metaKey) return;
  if (event.key === "/" && event.target !== input) {
    event.preventDefault();
    if (mobile.matches) showMenu(true);
    input.focus();
  } else if (event.key === "Enter" && event.target === input) {
    const result = items.find(entry => !entry.item.hidden);
    if (result) {
      const target = result.name.includes(input.value.trim().toLowerCase())
        ? result.item.firstElementChild : result.children.querySelector("a:not([hidden])");
      target.click();
    }
  } else if (event.key === "Escape") {
    if (toc.open) {
      toc.open = false;
      toc.querySelector("summary").focus();
    } else if (event.target === input && input.value) {
      input.value = "";
      filter();
    } else if (!shade.hidden) {
      showMenu(false);
      menu.focus();
    } else {
      input.blur();
    }
  }
});

// Match translated headings even when their names and fragments differ.
const headings = Array.from(document.querySelectorAll("article [data-alt]"));
const bar = document.querySelector(".bar");
let active, bookmark;
function selectHeading(heading) {
  if (active === heading) return;
  active = heading;
  const alt = heading?.dataset.alt;
  language.setAttribute("href", translation + (alt ? "#" + encodeURIComponent(alt) : ""));
  for (const link of current.nextElementSibling.children) {
    if (heading && decodeURIComponent(link.hash.slice(1)) === heading.id) link.setAttribute("aria-current", "location");
    else link.removeAttribute("aria-current");
  }
}
function syncAnchor() {
  let id;
  try { id = decodeURIComponent(location.hash.slice(1)); } catch { id = ""; }
  bookmark = document.getElementById(id);
  selectHeading(bookmark);
  revealCurrent();
}
window.addEventListener("hashchange", syncAnchor);
syncAnchor();
// Collapsing the mobile sidebar can move a bookmarked heading above the viewport.
if (mobile.matches && bookmark && bookmark.getBoundingClientRect().top < bar.offsetHeight) {
  bookmark.scrollIntoView();
}

// When reading past a bookmark, let the language switch follow the text.
let scheduled = false;
window.addEventListener("scroll", () => {
  if (scheduled) return;
  scheduled = true;
  requestAnimationFrame(() => {
    scheduled = false;
    const top = bar.offsetHeight;
    const anchor = active?.getBoundingClientRect().top;
    if (anchor >= top && anchor < innerHeight && active === bookmark) return;
    let section = null;
    for (const heading of headings) {
      if (heading.getBoundingClientRect().top > top + 26) break;
      if (heading.tagName !== "H1") section = heading;
    }
    selectHeading(section);
  });
}, {passive: true});

for (const button of document.querySelectorAll(".copy")) {
  const code = button.closest(".snippet").querySelector("code");
  const label = button.textContent;
  let timer;
  button.hidden = false;
  button.addEventListener("click", async () => {
    let copied = false;
    try {
      await navigator.clipboard.writeText(code.textContent);
      copied = true;
    } catch {
      const range = document.createRange();
      range.selectNodeContents(code);
      const selection = getSelection();
      selection.removeAllRanges();
      selection.addRange(range);
      copied = document.execCommand("copy");
      if (copied) selection.removeAllRanges();
    }
    button.textContent = copied ? (ko ? "복사됨" : "Copied") : (ko ? "직접 복사" : "Copy manually");
    clearTimeout(timer);
    timer = setTimeout(() => { button.textContent = label; }, 1800);
  });
}
