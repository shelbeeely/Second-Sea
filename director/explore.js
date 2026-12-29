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
  // The last sample is the landing walkway. Stop the vehicle at the pool.
  const rideCurve = new T.CatmullRomCurve3(route.points.slice(0, -1));
  rideCurve.arcLengthDivisions = 2048;
  const approach = rideCurve.points.length - 14;
  const distances = rideCurve.getLengths(rideCurve.points.length - 1);
  const portTime =
    (distances[approach] +
      0.77 * (distances[approach + 5] - distances[approach])) /
    distances.at(-1);
  const cabinLight = new T.PointLight(0xffd4a0, 5, 4);
  cabinLight.position.set(0, 1.25, 0.4);
  vehicle.add(cabinLight);
  vehicle.name = "Moving bathysphere";
  function simulate(t) {
    vehicle.position.copy(rideCurve.getPointAt(t));
    const tangent = rideCurve.getTangentAt(t);
    // The open hatch faces local -Z. Keep the deck level in vertical shafts.
    const h = Math.hypot(tangent.x, tangent.z);
    const mix = T.MathUtils.smoothstep(h, 0.08, 0.42);
    vehicle.rotation.y = Math.atan2(
      -(1 - mix + mix * tangent.x),
      -mix * tangent.z,
    );
    vehicle.updateMatrixWorld(true);
  }
  function mount() {
    if (mode === "Free") return;
    const offset = (x, y, z) =>
      new T.Vector3(x, y, z).applyMatrix4(vehicle.matrixWorld);
    if (mode === "Jack") {
      camera.position.copy(offset(0, 0.6, 0.45));
      camera.lookAt(offset(0, 0.53, -5));
    } else if (mode === "Follow") {
      camera.position.copy(offset(1.65, 1.35, 15));
      camera.lookAt(offset(0, 2.6, -5));
    } else {
      camera.position.copy(offset(17, 5, 12));
      camera.lookAt(offset(0, 1, -6));
    }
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
  scene.add(vehicle);
  scene.add(new T.HemisphereLight(0xb5f7ff, 0x567888, 1.6));
  const key = new T.DirectionalLight(0xffe4be, 1.65);
  key.position.set(-5, 10, 4);
  scene.add(key);
  const light = new T.PointLight(0xffebcb, 12, 18);
  vehicle.add(light);
  light.position.set(0, 1, -3.4);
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
  let mode = "Follow",
    ride = false,
    travel = portTime,
    last = performance.now(),
    dirty = true;
  function free() {
    mode = "Free";
    $("pov").value = mode;
    dirty = true;
  }
  function go(i) {
    free();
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
  $("pov").onchange = () => {
    mode = $("pov").value;
    $("places").value = "";
    dirty = true;
  };
  $("places").onchange = (e) => {
    if (e.target.value !== "") go(+e.target.value);
  };
  $("ride").onclick = () => {
    if (travel >= 1) travel = 0;
    ride = !ride;
    dirty = true;
  };
  $("seek").oninput = (e) => {
    ride = false;
    travel = +e.target.value;
    dirty = true;
  };
  $("port").onclick = () => {
    ride = false;
    travel = portTime;
    dirty = true;
  };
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
    free();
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
      free();
      const speed = dt * (keys.has("ShiftLeft") ? 45 : 4);
      const axis = (a, b) =>
        speed * (Number(keys.has(a)) - Number(keys.has(b)));
      camera.translateZ(axis("KeyS", "KeyW"));
      camera.translateX(axis("KeyD", "KeyA"));
      camera.position.y += axis("KeyE", "KeyQ");
    }
    if (ride) {
      travel = Math.min(1, travel + dt / 95);
      if (travel >= 1) ride = false;
    }
    simulate(travel);
    mount();
    $("seek").value = travel;
    $("ride").textContent = ride ? "Pause" : "Play";
    status.textContent = mode + " · " + (travel * 95).toFixed(2) + " s";
    canvas.dataset.pose = JSON.stringify([
      travel,
      vehicle.matrixWorld.elements,
    ]);
    renderer.render(scene, camera);
  }
  tick(last);
}
openWorld().catch((e) => (status.textContent = e.message));
