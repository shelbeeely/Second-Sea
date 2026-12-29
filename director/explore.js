import * as T from "three";
import { GLTFLoader } from "three/addons/loaders/GLTFLoader.js";
const $ = (id) => document.getElementById(id),
  status = $("status");
const renderer = new T.WebGLRenderer({ antialias: false });
const canvas = renderer.domElement;
document.body.prepend(canvas);
const camera = new T.PerspectiveCamera(74, 1, 0.045, 2200);
camera.rotation.order = "YXZ";
function resize() {
  const scale = Math.min(1, 1250 / innerWidth, 900 / innerHeight);
  renderer.setSize(innerWidth * scale, innerHeight * scale, false);
  camera.aspect = innerWidth / innerHeight;
  camera.updateProjectionMatrix();
}
onresize = resize;
resize();
async function openWorld() {
  const bytes = Uint8Array.fromBase64
    ? Uint8Array.fromBase64($("data").textContent)
    : Uint8Array.from(atob($("data").textContent), (c) => c.charCodeAt(0));
  $("data").remove();
  const { scene } = await new GLTFLoader().parseAsync(bytes.buffer, "");
  const marks = scene.userData.marks.map((p) => new T.Vector3(...p));
  marks.push(
    new T.Vector3(696, -260, -354),
    new T.Vector3(804, -201, -312),
    new T.Vector3(715, -260, -360),
  );
  const route = new T.CatmullRomCurve3(
    scene.userData.route.map((p) => new T.Vector3(...p)),
  );
  route.arcLengthDivisions = 2048;
  // Copy the vehicle before instancing so the original stays at Medical.
  const vehicleSource =
    scene.getObjectByName("bath_Vehicle_Complete_StaticMeshActor_34") ||
    scene.getObjectByProperty(
      "name",
      "bath_Vehicle_CompleteStaticMeshActor_34",
    );
  let source = vehicleSource;
  scene.traverse((o) => {
    if (!source && /^bath_Vehicle_Complete/i.test(o.name)) source = o;
  });
  const vehicle = new T.Group();
  if (!source) throw Error("Medical vehicle missing");
  const body = source.clone(true);
  body.position.set(0, 0, 0);
  body.quaternion.identity();
  body.updateMatrixWorld(true);
  body.position.sub(
    new T.Box3().setFromObject(body).getCenter(new T.Vector3()),
  );
  vehicle.add(body);
  const lamp = new T.PointLight(0xffbd71, 65, 13);
  lamp.position.set(-3, 2, 2);
  vehicle.add(lamp);
  const approach = new T.CatmullRomCurve3(
    scene.userData.route.slice(-14, -8).map((p) => new T.Vector3(...p)),
  );
  let outside = false;
  function track(t) {
    const center = approach.getPointAt(t);
    vehicle.position.copy(center);
    camera.position.copy(center).add(new T.Vector3(-15, 1.35, 1.65));
    camera.lookAt(center.clone().add(new T.Vector3(5, 2.6, 0)));
    $("seek").value = t;
  }
  // Keep the original transforms and reuse identical mesh/material pairs.
  scene.updateMatrixWorld(true);
  const groups = new Map();
  scene.traverse((o) => {
    if (!o.isMesh) return;
    const id = o.geometry.uuid + o.material.uuid;
    if (!groups.has(id)) groups.set(id, []);
    groups.get(id).push(o);
  });
  for (const batch of groups.values()) {
    const o = batch[0];
    if (!o.geometry.attributes.normal) o.geometry.computeVertexNormals();
    if (batch.length < 3 || batch.some((m) => m.matrixWorld.determinant() < 0))
      continue;
    const inst = new T.InstancedMesh(o.geometry, o.material, batch.length);
    batch.forEach((m, i) => {
      inst.setMatrixAt(i, m.matrixWorld);
      m.removeFromParent();
    });
    scene.add(inst);
  }
  vehicle.visible = false;
  scene.add(vehicle);
  scene.add(new T.HemisphereLight(0xb5f7ff, 0x567888, 1.6));
  const key = new T.DirectionalLight(0xffe4be, 1.65);
  key.position.set(-5, 10, 4);
  scene.add(key);
  const light = new T.PointLight(0xffebcb, 12, 18);
  scene.add(light);
  const sea = new T.Mesh(
    new T.RingGeometry(7, 1600, 128),
    new T.MeshPhongMaterial({
      color: 0x145968,
      transparent: true,
      opacity: 0.62,
      side: T.DoubleSide,
      depthWrite: false,
    }),
  );
  sea.rotation.x = -Math.PI / 2;
  sea.position.set(-21, 1.24, -46);
  scene.add(sea);
  scene.background = new T.Color(0x062731);
  scene.fog = new T.FogExp2(0x062731, 0.009);
  const keys = new Set();
  let ride = false,
    travel = 0,
    last = performance.now(),
    dirty = true;
  function go(i) {
    outside = false;
    vehicle.visible = false;
    travel = 0;
    $("seek").value = 0;
    ride = false;
    camera.position.copy(marks[i]);
    camera.lookAt(
      [
        new T.Vector3(-21, 22, -46),
        route.getPointAt(0.01),
        new T.Vector3(772, -237, -367),
        new T.Vector3(732, -229, -383),
        new T.Vector3(642, -213, -550),
        new T.Vector3(662, -209, -530),
        new T.Vector3(738, -252, -367),
        new T.Vector3(751, -232, -380),
        new T.Vector3(738, -259, -367),
      ][i],
    );
    dirty = true;
  }
  go(6);
  $("outside").onclick = () => {
    outside = true;
    vehicle.visible = true;
    ride = true;
    travel = 0;
    dirty = true;
    track(0);
  };
  $("places").onchange = (e) => go(+e.target.value);
  $("ride").onclick = () => {
    if (travel >= 1) travel = 0;
    ride = !ride;
    dirty = true;
  };
  $("seek").oninput = (e) => {
    ride = false;
    travel = +e.target.value;
    follow();
    dirty = true;
  };
  function follow() {
    if (outside) {
      track(travel);
      return;
    }
    camera.position.copy(route.getPointAt(travel));
    camera.lookAt(camera.position.clone().add(route.getTangentAt(travel)));
    $("seek").value = travel;
  }
  onkeydown = (e) => keys.add(e.code);
  onkeyup = (e) => keys.delete(e.code);
  onblur = () => keys.clear();
  for (const el of document.querySelectorAll("[data-key]")) {
    el.onpointerdown = (e) => {
      el.setPointerCapture(e.pointerId);
      keys.add(el.dataset.key);
    };
    el.onlostpointercapture = () => keys.delete(el.dataset.key);
  }
  let pointer;
  canvas.onpointerdown = (e) => {
    canvas.setPointerCapture(e.pointerId);
    pointer = [e.clientX, e.clientY];
  };
  canvas.onlostpointercapture = () => (pointer = null);
  canvas.onpointermove = (e) => {
    if (!pointer) return;
    ride = false;
    camera.rotation.y -= (e.clientX - pointer[0]) * 0.004;
    camera.rotation.x = T.MathUtils.clamp(
      camera.rotation.x - (e.clientY - pointer[1]) * 0.004,
      -1.57,
      1.57,
    );
    pointer = [e.clientX, e.clientY];
    dirty = true;
  };
  onresize = () => {
    resize();
    dirty = true;
  };
  function tick(now) {
    requestAnimationFrame(tick);
    const dt = Math.min(0.15, (now - last) / 1000);
    last = now;
    if (!dirty && !keys.size && !ride) return;
    dirty = false;
    if (keys.size) {
      ride = false;
      const speed = dt * (keys.has("ShiftLeft") ? 45 : 4);
      const axis = (a, b) =>
        speed * (Number(keys.has(a)) - Number(keys.has(b)));
      camera.translateZ(axis("KeyS", "KeyW"));
      camera.translateX(axis("KeyD", "KeyA"));
      camera.position.y += axis("KeyE", "KeyQ");
    }
    if (ride) {
      travel = Math.min(1, travel + dt / (outside ? 19 : 95));
      follow();
      if (travel >= 1) ride = false;
    }
    $("ride").textContent = ride ? "Pause" : "Ride";
    light.position.copy(camera.position);
    status.textContent =
      (ride ? (outside ? "Follow  ·  " : "Ride  ·  ") : "Free camera  ·  ") +
      camera.position.toArray().map(Math.round).join("  /  ");
    scene.fog.density = camera.position.y < -170 ? 0.014 : 0.003;
    renderer.render(scene, camera);
  }
  tick(last);
}
openWorld().catch((e) => (status.textContent = e.message));
