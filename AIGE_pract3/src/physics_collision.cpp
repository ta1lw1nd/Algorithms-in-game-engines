#include "physics_collision.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include "physics_math.h"

namespace Engine {

    using namespace pm;

    namespace {

        bool SphereSphere(const RigidBody& a, const RigidBody& b, Manifold& m) {
            Vector3 d = Sub(b.position, a.position);
            float ra = a.desc.radius, rb = b.desc.radius;
            float dist = Length(d);
            if (dist > ra + rb) return false;
            Vector3 n = dist > 1e-8f ? Mul(d, 1.0f / dist) : Vector3{ 0, 1, 0 };
            float depth = ra + rb - dist;
            m.normal = n;
            m.count = 1;
            m.points[0] = Add(a.position, Mul(n, ra - depth * 0.5f));
            m.depths[0] = depth;
            return true;
        }

        // Нормаль у m спрямована від сфери до коробки.
        bool SphereBox(const RigidBody& s, const RigidBody& b, Manifold& m) {
            const Mat3& R = b.rotationMatrix;
            Vector3 h = b.desc.halfExtents;
            Vector3 local = MulVecT(R, Sub(s.position, b.position));
            Vector3 closest = { fmaxf(-h.x, fminf(h.x, local.x)), fmaxf(-h.y, fminf(h.y, local.y)), fmaxf(-h.z, fminf(h.z, local.z)) };
            Vector3 diff = Sub(local, closest);
            float d2 = LengthSqr(diff);
            float r = s.desc.radius;

            Vector3 nLocal, pLocal;
            float depth;
            if (d2 > 1e-12f) {
                float dist = sqrtf(d2);
                if (dist > r) return false;
                nLocal = Mul(diff, 1.0f / dist);
                pLocal = closest;
                depth = r - dist;
            } else {
                // центр сфери всередині коробки: виштовхуємо через найближчу грань
                float gap[3] = { h.x - fabsf(local.x), h.y - fabsf(local.y), h.z - fabsf(local.z) };
                int k = (gap[0] <= gap[1] && gap[0] <= gap[2]) ? 0 : (gap[1] <= gap[2] ? 1 : 2);
                float sign = At(local, k) >= 0.0f ? 1.0f : -1.0f;
                nLocal = { 0, 0, 0 };
                (k == 0 ? nLocal.x : (k == 1 ? nLocal.y : nLocal.z)) = sign;
                pLocal = local;
                (k == 0 ? pLocal.x : (k == 1 ? pLocal.y : pLocal.z)) = sign * At(h, k);
                depth = r + gap[k];
            }
            Vector3 nWorld = MulVec(R, nLocal);                 // від коробки до сфери
            m.normal = Neg(nWorld);
            m.count = 1;
            m.points[0] = Add(b.position, MulVec(R, pLocal));
            m.depths[0] = depth;
            return true;
        }

        // Відсікання опуклого полігона (Sutherland-Hodgman) півпростором dot(p - c, n) <= limit.
        int ClipPolygon(const Vector3* in, int n, Vector3 c, Vector3 normal, float limit, Vector3* out) {
            int count = 0;
            for (int i = 0; i < n; ++i) {
                Vector3 cur = in[i], nxt = in[(i + 1) % n];
                float dc = Dot(Sub(cur, c), normal) - limit;
                float dn = Dot(Sub(nxt, c), normal) - limit;
                if (dc <= 0.0f) out[count++] = cur;
                if ((dc < 0.0f && dn > 0.0f) || (dc > 0.0f && dn < 0.0f)) {
                    float t = dc / (dc - dn);
                    out[count++] = Add(cur, Mul(Sub(nxt, cur), t));
                }
            }
            return count;
        }

        // Контактний маніфест грань-грань: інцидентна грань відсікається бічними площинами опорної грані,
        // залишаються точки під площиною опорної грані. До 4 точок (глибока, найдальша і дві крайні за площею).
        void AddFaceContacts(const RigidBody& ref, int refAxis, Vector3 refNormal, const RigidBody& inc, Manifold& m) {
            Vector3 ru[3] = { Axis(ref.rotationMatrix, 0), Axis(ref.rotationMatrix, 1), Axis(ref.rotationMatrix, 2) };
            Vector3 iu[3] = { Axis(inc.rotationMatrix, 0), Axis(inc.rotationMatrix, 1), Axis(inc.rotationMatrix, 2) };
            Vector3 rh = ref.desc.halfExtents, ih = inc.desc.halfExtents;

            // інцидентна грань - та, нормаль якої найбільше протилежна refNormal
            int ik = 0;
            float bestDot = FLT_MAX, sgn = 1.0f;
            for (int k = 0; k < 3; ++k) {
                float d = Dot(iu[k], refNormal);
                if (d < bestDot) { bestDot = d; ik = k; sgn = 1.0f; }
                if (-d < bestDot) { bestDot = -d; ik = k; sgn = -1.0f; }
            }
            int ja = (ik + 1) % 3, jb = (ik + 2) % 3;
            Vector3 fc = Add(inc.position, Mul(iu[ik], sgn * At(ih, ik)));
            Vector3 ea = Mul(iu[ja], At(ih, ja)), eb = Mul(iu[jb], At(ih, jb));
            Vector3 poly[16], tmp[16];
            poly[0] = Add(fc, Add(ea, eb));
            poly[1] = Add(fc, Sub(ea, eb));
            poly[2] = Sub(fc, Add(ea, eb));
            poly[3] = Add(fc, Sub(eb, ea));
            int n = 4;

            for (int j = 0; j < 3 && n > 0; ++j) {
                if (j == refAxis) continue;
                n = ClipPolygon(poly, n, ref.position, ru[j], At(rh, j), tmp);
                for (int i = 0; i < n; ++i) poly[i] = tmp[i];
                if (n == 0) break;
                n = ClipPolygon(poly, n, ref.position, Neg(ru[j]), At(rh, j), tmp);
                for (int i = 0; i < n; ++i) poly[i] = tmp[i];
            }

            const float margin = 0.01f;     // майже дотичні точки теж дають контакт (стійкість стосу)
            Vector3 pts[16];
            float depths[16];
            int cnt = 0;
            for (int i = 0; i < n; ++i) {
                float d = Dot(Sub(poly[i], ref.position), refNormal) - At(rh, refAxis);
                if (d > margin) continue;
                pts[cnt] = poly[i];
                depths[cnt] = fmaxf(-d, 0.0f);
                ++cnt;
            }
            if (cnt == 0) return;

            int chosen[4];
            int nc = 0;
            if (cnt <= 4) {
                for (int i = 0; i < cnt; ++i) chosen[nc++] = i;
            } else {
                int i0 = 0;
                for (int i = 1; i < cnt; ++i) if (depths[i] > depths[i0]) i0 = i;
                int i1 = i0;
                float far = -1.0f;
                for (int i = 0; i < cnt; ++i) {
                    float d = LengthSqr(Sub(pts[i], pts[i0]));
                    if (d > far) { far = d; i1 = i; }
                }
                chosen[nc++] = i0;
                if (i1 != i0) chosen[nc++] = i1;
                Vector3 e = Sub(pts[i1], pts[i0]);
                int iPos = -1, iNeg = -1;
                float aPos = 1e-8f, aNeg = -1e-8f;
                for (int i = 0; i < cnt; ++i) {
                    float area = Dot(Cross(e, Sub(pts[i], pts[i0])), refNormal);
                    if (area > aPos) { aPos = area; iPos = i; }
                    if (area < aNeg) { aNeg = area; iNeg = i; }
                }
                if (iPos >= 0) chosen[nc++] = iPos;
                if (iNeg >= 0) chosen[nc++] = iNeg;
            }
            for (int i = 0; i < nc && m.count < 4; ++i) {
                m.points[m.count] = pts[chosen[i]];
                m.depths[m.count] = depths[chosen[i]];
                ++m.count;
            }
        }

        bool BoxBox(const RigidBody& A, const RigidBody& B, Manifold& m) {
            Vector3 ua[3] = { Axis(A.rotationMatrix, 0), Axis(A.rotationMatrix, 1), Axis(A.rotationMatrix, 2) };
            Vector3 ub[3] = { Axis(B.rotationMatrix, 0), Axis(B.rotationMatrix, 1), Axis(B.rotationMatrix, 2) };
            Vector3 hA = A.desc.halfExtents, hB = B.desc.halfExtents;
            Vector3 t = Sub(B.position, A.position);

            float bestScore = FLT_MAX, bestOverlap = 0.0f;
            Vector3 bestAxis = { 0, 1, 0 };
            int bestIdx = -1;

            auto test = [&](Vector3 L, int idx) -> bool {
                float len = Length(L);
                if (len < 1e-6f) return true;       // майже паралельні ребра - вісь вироджена
                L = Mul(L, 1.0f / len);
                float rA = fabsf(Dot(ua[0], L)) * hA.x + fabsf(Dot(ua[1], L)) * hA.y + fabsf(Dot(ua[2], L)) * hA.z;
                float rB = fabsf(Dot(ub[0], L)) * hB.x + fabsf(Dot(ub[1], L)) * hB.y + fabsf(Dot(ub[2], L)) * hB.z;
                float overlap = rA + rB - fabsf(Dot(t, L));
                if (overlap < 0.0f) return false;
                float score = overlap + (idx >= 6 ? 0.005f : 0.0f);   // грані краще за ребра при близьких значеннях
                if (score < bestScore) { bestScore = score; bestOverlap = overlap; bestAxis = L; bestIdx = idx; }
                return true;
            };

            for (int i = 0; i < 3; ++i) if (!test(ua[i], i)) return false;
            for (int i = 0; i < 3; ++i) if (!test(ub[i], 3 + i)) return false;
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    if (!test(Cross(ua[i], ub[j]), 6 + i * 3 + j)) return false;
            if (bestIdx < 0) return false;

            Vector3 n = bestAxis;
            if (Dot(n, t) < 0.0f) n = Neg(n);
            m.normal = n;
            m.count = 0;

            if (bestIdx < 3) {
                AddFaceContacts(A, bestIdx, n, B, m);
            } else if (bestIdx < 6) {
                AddFaceContacts(B, bestIdx - 3, Neg(n), A, m);
            } else {
                int i = (bestIdx - 6) / 3, j = (bestIdx - 6) % 3;
                Vector3 pA = A.position, pB = B.position;
                for (int k = 0; k < 3; ++k) {
                    if (k != i) pA = Add(pA, Mul(ua[k], (Dot(ua[k], n) >= 0.0f ? 1.0f : -1.0f) * At(hA, k)));
                    if (k != j) pB = Add(pB, Mul(ub[k], (Dot(ub[k], n) >= 0.0f ? -1.0f : 1.0f) * At(hB, k)));
                }
                // найближчі точки між прямими pA + s*ua[i] та pB + u*ub[j]
                Vector3 d1 = ua[i], d2 = ub[j], r = Sub(pA, pB);
                float b = Dot(d1, d2), c = Dot(d1, r), f = Dot(d2, r);
                float denom = 1.0f - b * b;
                float s = denom > 1e-6f ? (b * f - c) / denom : 0.0f;
                float u = b * s + f;
                m.points[0] = Mul(Add(Add(pA, Mul(d1, s)), Add(pB, Mul(d2, u))), 0.5f);
                m.depths[0] = bestOverlap;
                m.count = 1;
            }

            if (m.count == 0) {
                // запасний варіант: опорна точка тіла B проти нормалі
                Vector3 p = B.position;
                for (int k = 0; k < 3; ++k) p = Add(p, Mul(ub[k], (Dot(ub[k], n) >= 0.0f ? -1.0f : 1.0f) * At(hB, k)));
                m.points[0] = p;
                m.depths[0] = bestOverlap;
                m.count = 1;
            }
            return true;
        }

        bool RaySphere(const RigidBody& b, const Ray& ray, float maxDistance, float& t, Vector3& normal) {
            Vector3 oc = Sub(ray.position, b.position);
            float r = b.desc.radius;
            float cc = Dot(oc, oc) - r * r;
            if (cc <= 0.0f) { t = 0.0f; normal = Neg(ray.direction); return true; }
            float bb = Dot(oc, ray.direction);
            float disc = bb * bb - cc;
            if (disc < 0.0f) return false;
            t = -bb - sqrtf(disc);
            if (t < 0.0f || t > maxDistance) return false;
            normal = Normalize(Add(oc, Mul(ray.direction, t)));
            return true;
        }

        bool RayBoxShape(const RigidBody& b, const Ray& ray, float maxDistance, float& t, Vector3& normal) {
            const Mat3& R = b.rotationMatrix;
            Vector3 o = MulVecT(R, Sub(ray.position, b.position));
            Vector3 d = MulVecT(R, ray.direction);
            Vector3 h = b.desc.halfExtents;
            float tmin = 0.0f, tmax = maxDistance;
            int axisHit = -1;
            float signHit = 1.0f;
            for (int a = 0; a < 3; ++a) {
                float oa = At(o, a), da = At(d, a), ha = At(h, a);
                if (fabsf(da) < 1e-9f) {
                    if (oa < -ha || oa > ha) return false;
                    continue;
                }
                float t1 = (-ha - oa) / da, t2 = (ha - oa) / da;
                float s = -1.0f;                    // вхід через грань -ha (нормаль -e_a), якщо da > 0
                if (t1 > t2) { std::swap(t1, t2); s = 1.0f; }
                if (t1 > tmin) { tmin = t1; axisHit = a; signHit = s; }
                tmax = fminf(tmax, t2);
                if (tmin > tmax) return false;
            }
            t = tmin;
            if (axisHit < 0) { normal = Neg(ray.direction); return true; }      // початок усередині
            Vector3 nl = { 0, 0, 0 };
            (axisHit == 0 ? nl.x : (axisHit == 1 ? nl.y : nl.z)) = signHit;
            normal = MulVec(R, nl);
            return true;
        }
    }

    bool CollideBodies(const RigidBody& a, const RigidBody& b, Manifold& out) {
        out.count = 0;
        bool sa = a.desc.shape == ShapeType::Sphere, sb = b.desc.shape == ShapeType::Sphere;
        if (sa && sb) return SphereSphere(a, b, out);
        if (sa && !sb) return SphereBox(a, b, out);
        if (!sa && sb) {
            if (!SphereBox(b, a, out)) return false;
            out.normal = Neg(out.normal);       // тепер від a (коробка) до b (сфера)
            return true;
        }
        return BoxBox(a, b, out);
    }

    bool RaycastBody(const RigidBody& body, const Ray& ray, float maxDistance, float& distance, Vector3& normal) {
        return body.desc.shape == ShapeType::Sphere ? RaySphere(body, ray, maxDistance, distance, normal)
                                                    : RayBoxShape(body, ray, maxDistance, distance, normal);
    }

}
