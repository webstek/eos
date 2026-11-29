#include "data/testscenes.hpp"

#include <cassert>

int main() {
  using namespace eos;
  const auto jade = objMaterialTest(0);
  const auto reference = objMaterialSeries(0);
  constexpr R1 scale = 0.02f;

  for (const R2 uv : {R2(0, 0), R2(0.5f, 0.5f), R2(1, 1)}) {
    const CameraSampleCtx ctx = {uv, R2(0.5f)};
    const Ray a = jade->camera->sampleRay(ctx).ray;
    const Ray b = reference->camera->sampleRay(ctx).ray;
    assert((a.o - scale * b.o).norm() < 0.00001f);
    assert((a.u - b.u).norm() < 0.00001f);
  }

  const Bounds jade_pedestal = jade->instances[0].bounds();
  const Bounds reference_pedestal = reference->instances[0].bounds();
  assert((jade_pedestal.lb - scale * reference_pedestal.lb).norm() < 0.00001f);
  assert((jade_pedestal.ub - scale * reference_pedestal.ub).norm() < 0.00001f);
}
