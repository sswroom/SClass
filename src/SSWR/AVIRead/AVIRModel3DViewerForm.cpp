#include "Stdafx.h"
#include "Data/DateTimeUtil.h"
#include "Data/Sort/ArtificialQuickSort.h"
#include "Math/Math_C.h"
#include "Math/Vector3D.h"
#include "Media/Engine3DFactory.h"
#include "Media/Model3DTextureRenderer.h"
#include "SSWR/AVIRead/AVIRModel3DViewerForm.h"
#include "SSWR/AVIRead/AVIRModel3DViewerPicking.hpp"
#include <stdio.h>

class SSWR::AVIRead::AVIRModel3DViewerForm::ModelControl : public UI::GUICustomDraw
{
	struct ViewTriangle
	{
		Math::Coord2DDbl points[3];
		Double depth;
		Double light;
		UIntOS modelIndex;
	};

	struct TextureImage
	{
		Optional<Media::StaticImage> image;
		Bool owned;
		Bool failed;
	};

	class ViewTriangleComparator : public Data::Comparator<ViewTriangle>
	{
	public:
		virtual IntOS Compare(ViewTriangle a, ViewTriangle b) const
		{
			if (a.depth < b.depth) return -1;
			if (a.depth > b.depth) return 1;
			return 0;
		}
	};

	NN<Math::Model3D> model;
	Bool mouseDown;
	Math::Coord2D<IntOS> lastMouse;
	Double yaw;
	Double pitch;
	Double panX;
	Double panY;
	Double zoom;
	NN<Media::Engine3D> engine3d;
	Optional<Media::Engine3DScene> scene;
	UInt64 frameCount;
	ViewTriangle *viewTris;
	UIntOS viewTriCap;
	TextureImage *textures;
	UIntOS textureCount;
	Bool hasTextures;
	Bool softwareTexturesReady;
	Bool hardwareTextureFailed;
	Optional<UI::GUILabel> lblPosition;
	Bool frameValid;
	Bool frameHardware;
	Math::Size2D<UIntOS> frameSize;

	void SetPositionText(Text::CStringNN text)
	{
		NN<UI::GUILabel> label;
		if (this->lblPosition.SetTo(label))
			label->SetText(text);
	}

	void GetCamera(Math::Size2D<UIntOS> frameSize, Media::Engine3D::CameraState &camera)
	{
		Math::Vector3D minPt;
		Math::Vector3D maxPt;
		this->model->GetBounds(minPt, maxPt);

		Math::Vector3D centerPt = (minPt + maxPt) * 0.5;
		Double extent = Math_Max(maxPt.GetX() - minPt.GetX(), Math_Max(maxPt.GetY() - minPt.GetY(), maxPt.GetZ() - minPt.GetZ()));
		if (extent <= 1e-20)
			extent = 1;

		camera.fovDeg = 45;
		camera.hAngle = this->yaw;
		camera.vAngle = this->pitch;
		Double aspect = UIntOS2Double(frameSize.x) / UIntOS2Double(frameSize.y);
		Double fitRatio = Math_Min(1.0, aspect);
		Double camDist = extent * 0.5 / (Math_Tan(camera.fovDeg * Math::PI / 360.0) * 0.76 * fitRatio * this->zoom);
		Double cosPitch = Math_Cos(this->pitch);
		Double sinYaw = Math_Sin(this->yaw);
		Double cosYaw = Math_Cos(this->yaw);
		Double sinPitch = Math_Sin(this->pitch);
		Double worldPerPixel = extent / (UIntOS2Double(frameSize.y) * 0.76 * fitRatio * this->zoom);
		Math::Vector3D right(-sinYaw, cosYaw, 0);
		Math::Vector3D up(-cosYaw * sinPitch, -sinYaw * sinPitch, cosPitch);
		centerPt = centerPt - right * (this->panX * worldPerPixel) + up * (this->panY * worldPerPixel);
		camera.targetPos = centerPt;
		camera.camPos = centerPt + Math::Vector3D(camDist * cosPitch * cosYaw, camDist * cosPitch * sinYaw, camDist * sinPitch);
	}

	Bool RenderHardware(NN<Media::DrawImage> dimg)
	{
		if (this->hardwareTextureFailed)
			return false;
		NN<Media::Engine3DScene> scene;
		if (!this->scene.SetTo(scene) || this->model->GetCount() == 0)
			return false;
		Math::Size2D<UInt32> frameSize((UInt32)dimg->GetWidth(), (UInt32)dimg->GetHeight());
		if (frameSize.x == 0 || frameSize.y == 0)
			return false;
		Media::Engine3D::CameraState camera;
		this->GetCamera(Math::Size2D<UIntOS>(frameSize.x, frameSize.y), camera);

		if (!this->engine3d->BeginFrame(scene, frameSize))
			return false;
		Bool ret = this->engine3d->RenderModel3D(camera, this->model);
		this->engine3d->EndFrame();
		if (!ret && this->hasTextures)
		{
			fprintf(stderr, "Model3D viewer: Vulkan rendering failed; using software rendering.\n");
			this->hardwareTextureFailed = true;
		}
		return ret;
	}

	void UpdatePosition(Math::Coord2D<IntOS> pos)
	{
		Math::Size2D<UIntOS> size = this->GetSizeP();
		Math::Vector3D hit;
		Bool found = false;
		if (this->frameValid && size.x == this->frameSize.x && size.y == this->frameSize.y &&
			pos.x >= 0 && pos.y >= 0 && (UIntOS)pos.x < size.x && (UIntOS)pos.y < size.y)
		{
			UIntOS count = this->model->GetCount();
			if (this->frameHardware)
			{
				Media::Engine3D::CameraState camera;
				this->GetCamera(size, camera);
				Math::Vector3D forward = (camera.targetPos - camera.camPos).Normalized();
				Math::Vector3D right = forward.CrossProduct(Math::Vector3D(0, 0, 1)).Normalized();
				Math::Vector3D up = right.CrossProduct(forward).Normalized();
				Double tanHalfFov = Math_Tan(camera.fovDeg * Math::PI / 360.0);
				Double x = (2.0 * IntOS2Double(pos.x) / UIntOS2Double(size.x) - 1.0) * tanHalfFov * UIntOS2Double(size.x) / UIntOS2Double(size.y);
				Double y = (1.0 - 2.0 * IntOS2Double(pos.y) / UIntOS2Double(size.y)) * tanHalfFov;
				// The forward component is one, so the ray parameter is camera-space depth.
				Math::Vector3D direction = forward + right * x + up * y;
				Double camDistance = (camera.camPos - camera.targetPos).GetLength();
				Double nearZ = Math_Max(0.000001, camDistance * 0.01);
				Double farZ = Math_Max(nearZ * 2.0, camDistance * 10.0);
				Double closest = farZ;
				for (UIntOS i = 0; i < count; i++)
				{
					NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(this->model->GetItemNoCheck(i));
					Double distance;
					if (AVIRModel3DViewerPicking::RayTriangle(camera.camPos, direction, tri->pt1, tri->pt2, tri->pt3, distance) &&
						distance >= nearZ && distance < closest)
					{
						closest = distance;
						found = true;
					}
				}
				if (found)
					hit = camera.camPos + direction * closest;
			}
			else
			{
				// The software renderer paints triangles in sorted order.
				while (count > 0)
				{
					ViewTriangle &viewTri = this->viewTris[--count];
					NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(this->model->GetItemNoCheck(viewTri.modelIndex));
					if (AVIRModel3DViewerPicking::ScreenTriangle(Math::Coord2DDbl(IntOS2Double(pos.x), IntOS2Double(pos.y)), viewTri.points, tri->pt1, tri->pt2, tri->pt3, hit))
					{
						found = true;
						break;
					}
				}
			}
		}
		if (found)
		{
			Text::StringBuilderUTF8 sb;
			sb.AppendC(UTF8STRC("X: "));
			sb.AppendDouble(hit.GetX());
			sb.AppendC(UTF8STRC("  Y: "));
			sb.AppendDouble(hit.GetY());
			sb.AppendC(UTF8STRC("  Z: "));
			sb.AppendDouble(hit.GetZ());
			this->SetPositionText(sb.ToCString());
		}
		else
		{
			this->SetPositionText(CSTR(""));
		}
	}

	void PrepareSoftwareTextures()
	{
		if (this->softwareTexturesReady)
			return;
		this->softwareTexturesReady = true;
		for (UIntOS i = 0; i < this->textureCount; i++)
		{
			NN<Math::Model3D::Texture> texture;
			NN<Media::RasterImage> image;
			if (!this->model->GetTexture(i).SetTo(texture) || !texture->image.SetTo(image))
				continue;
			if (image->GetImageClass() == Media::RasterImage::ImageClass::StaticImage && image->info.fourcc == 0 && image->info.pf == Media::PF_B8G8R8A8)
			{
				this->textures[i].image = NN<Media::StaticImage>::ConvertFrom(image);
			}
			else
			{
				NN<Media::StaticImage> copy = image->CreateStaticImage();
				if (copy->ToB8G8R8A8())
				{
					this->textures[i].image = copy;
					this->textures[i].owned = true;
				}
				else
				{
					this->textures[i].failed = true;
					fprintf(stderr, "Model3D viewer: unsupported texture format: %s\n", texture->name->v.Ptr());
					copy.Delete();
				}
			}
		}
	}

protected:
	virtual void OnSizeChanged(Bool updateScn)
	{
		UI::GUICustomDraw::OnSizeChanged(updateScn);
		this->frameValid = false;
		this->SetPositionText(CSTR(""));
	}

	virtual UI::EventState OnMouseDown(Math::Coord2D<IntOS> scnPos, UI::GUIControl::MouseButton btn)
	{
		this->SetPositionText(CSTR(""));
		this->SetCapture();
		this->mouseDown = true;
		this->lastMouse = scnPos;
		this->Focus();
		return UI::EventState::StopEvent;
	}

	virtual UI::EventState OnMouseUp(Math::Coord2D<IntOS> scnPos, UI::GUIControl::MouseButton btn)
	{
		this->ReleaseCapture();
		this->mouseDown = false;
		return UI::EventState::StopEvent;
	}

	virtual void OnMouseMove(Math::Coord2D<IntOS> scnPos)
	{
		if (this->mouseDown)
		{
			Math::Coord2D<IntOS> diff = scnPos - this->lastMouse;
			if (this->IsControlDown())
			{
				this->yaw += IntOS2Double(diff.x) * 0.01;
				this->pitch += IntOS2Double(diff.y) * 0.01;
				if (this->pitch < -1.5) this->pitch = -1.5;
				if (this->pitch > 1.5) this->pitch = 1.5;
			}
			else
			{
				this->panX += IntOS2Double(diff.x);
				this->panY += IntOS2Double(diff.y);
			}
			this->lastMouse = scnPos;
			this->frameValid = false;
			this->Redraw();
		}
		else
		{
			this->UpdatePosition(scnPos);
		}
	}

	virtual UI::EventState OnMouseWheel(Math::Coord2D<IntOS> scnPos, Int32 delta)
	{
		if (delta == 0)
			return UI::EventState::StopEvent;
		this->zoom *= delta > 0 ? 1.15 : 0.87;
		if (this->zoom < 0.05) this->zoom = 0.05;
		if (this->zoom > 100) this->zoom = 100;
		this->frameValid = false;
		this->SetPositionText(CSTR(""));
		this->Redraw();
		return UI::EventState::StopEvent;
	}

	virtual void OnDraw(NN<Media::DrawImage> dimg)
	{
		this->frameCount++;
		this->frameValid = false;
		this->frameSize = Math::Size2D<UIntOS>((UIntOS)dimg->GetWidth(), (UIntOS)dimg->GetHeight());
		if (RenderHardware(dimg))
		{
			this->frameHardware = true;
			this->frameValid = true;
			return;
		}

		NN<Media::DrawBrush> background = dimg->NewBrushARGB(0xfff2f4f3);
		dimg->DrawRect(Math::Coord2DDbl(0, 0), dimg->GetSize(), nullptr, background);
		dimg->DelBrush(background);

		UIntOS triCount = this->model->GetCount();
		if (triCount == 0) return;
		Math::Vector3D minPt;
		Math::Vector3D maxPt;
		this->model->GetBounds(minPt, maxPt);
		Math::Vector3D centerPt = (minPt + maxPt) * 0.5;
		Double extent = Math_Max(maxPt.GetX() - minPt.GetX(), Math_Max(maxPt.GetY() - minPt.GetY(), maxPt.GetZ() - minPt.GetZ()));
		if (extent <= 1e-20) extent = 1;
		Double scale = Math_Min(dimg->GetWidth(), dimg->GetHeight()) * 0.76 / extent * this->zoom;
		Double sinYaw = Math_Sin(this->yaw);
		Double cosYaw = Math_Cos(this->yaw);
		Double sinPitch = Math_Sin(this->pitch);
		Double cosPitch = Math_Cos(this->pitch);
		Double screenCX = dimg->GetWidth() * 0.5;
		Double screenCY = dimg->GetHeight() * 0.5;
		UIntOS i = 0;
		if (this->viewTriCap < triCount)
		{
			UIntOS newCap = this->viewTriCap;
			if (newCap < 256)
				newCap = 256;
			while (newCap < triCount)
			{
				UIntOS nextCap = newCap << 1;
				if (nextCap <= newCap)
				{
					newCap = triCount;
					break;
				}
				newCap = nextCap;
			}
			ViewTriangle *newTris = new ViewTriangle[newCap];
			if (this->viewTris)
				delete [] this->viewTris;
			this->viewTris = newTris;
			this->viewTriCap = newCap;
		}
		ViewTriangle *viewTris = this->viewTris;
		while (i < triCount)
		{
			ViewTriangle &viewTri = viewTris[i];
			NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(this->model->GetItemNoCheck(i));
			viewTri.modelIndex = i;
			Math::Vector3D pts[3];
			pts[0] = tri->pt1 - centerPt;
			pts[1] = tri->pt2 - centerPt;
			pts[2] = tri->pt3 - centerPt;
			Double vx[3];
			Double vy[3];
			Double vz[3];
			UIntOS j = 0;
			while (j < 3)
			{
				Double rx = pts[j].GetX() * cosYaw - pts[j].GetY() * sinYaw;
				Double ry = pts[j].GetX() * sinYaw + pts[j].GetY() * cosYaw;
				vx[j] = rx;
				vy[j] = ry * cosPitch - pts[j].GetZ() * sinPitch;
				vz[j] = ry * sinPitch + pts[j].GetZ() * cosPitch;
				viewTri.points[j] = Math::Coord2DDbl(screenCX + this->panX + rx * scale, screenCY + this->panY - vy[j] * scale);
				j++;
			}
			viewTri.depth = (vz[0] + vz[1] + vz[2]) / 3.0;
			Double ax = vx[1] - vx[0];
			Double ay = vy[1] - vy[0];
			Double az = vz[1] - vz[0];
			Double bx = vx[2] - vx[0];
			Double by = vy[2] - vy[0];
			Double bz = vz[2] - vz[0];
			Double nx = ay * bz - az * by;
			Double ny = az * bx - ax * bz;
			Double nz = ax * by - ay * bx;
			Double nLen = Math_Sqrt(nx * nx + ny * ny + nz * nz);
			Double dot = nLen > 1e-20 ? Math_Abs((nx * 0.25 - ny * 0.35 + nz * 0.9) / nLen) : 0.3;
			viewTri.light = 0.30 + 0.65 * dot;
			i++;
		}
		if (triCount > 1)
		{
			ViewTriangleComparator comparator;
			Data::Sort::ArtificialQuickSort::Sort<ViewTriangle>(viewTris, comparator, 0, (IntOS)triCount - 1);
		}
		this->frameHardware = false;
		this->frameValid = true;

		if (this->hasTextures)
		{
			this->PrepareSoftwareTextures();
			Math::Size2D<UIntOS> frameSize((UIntOS)dimg->GetWidth(), (UIntOS)dimg->GetHeight());
			if (frameSize.x == 0 || frameSize.y == 0)
				return;
			Media::StaticImage frame(frameSize, 0, 32, Media::PF_B8G8R8A8, 0, dimg->GetColorProfile(), Media::ColorProfile::YUVT_UNKNOWN, Media::AT_ALPHA_ALL_FF, Media::YCOFST_C_CENTER_LEFT);
			frame.FillColor(0xfff2f4f3);
			for (i = 0; i < triCount; i++)
			{
				ViewTriangle &viewTri = viewTris[i];
				NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(this->model->GetItemNoCheck(viewTri.modelIndex));
				UIntOS level = (UIntOS)((viewTri.light - 0.30) / 0.65 * 15.0);
				if (level > 15) level = 15;
				UInt32 shade = 96 + (UInt32)level * 10;
				UInt32 color = 0xff000000 | (shade << 16) | ((shade + 18) << 8) | (shade + 6);
				Optional<const Media::StaticImage> image = nullptr;
				Bool repeatU = false;
				Bool repeatV = false;
				NN<Math::Model3D::Texture> texture;
				if (tri->texture.hasUV && tri->texture.textureIndex < this->textureCount && this->model->GetTexture(tri->texture.textureIndex).SetTo(texture))
				{
					TextureImage &cached = this->textures[tri->texture.textureIndex];
					image = cached.image;
					repeatU = texture->repeatU;
					repeatV = texture->repeatV;
					if (cached.failed)
						color = 0xffff00ff;
				}
				Media::Model3DTextureRenderer::DrawTriangle(frame, viewTri.points, tri->texture.uv, image, repeatU, repeatV, color);
			}
			if (!dimg->DrawSImagePt(frame, Math::Coord2DDbl(0, 0)))
				fprintf(stderr, "Model3D viewer: could not draw software frame.\n");
			return;
		}

		NN<Media::DrawBrush> brushes[16];
		i = 0;
		while (i < 16)
		{
			UInt32 level = 96 + (UInt32)i * 10;
			UInt32 color = 0xff000000 | (level << 16) | ((level + 18) << 8) | (level + 6);
			brushes[i] = dimg->NewBrushARGB(color);
			i++;
		}
		i = 0;
		UIntOS j = triCount;
		while (i < j)
		{
			ViewTriangle &tri = viewTris[i];
			UIntOS level = (UIntOS)((tri.light - 0.30) / 0.65 * 15.0);
			if (level > 15) level = 15;
			dimg->DrawPolygon(tri.points, 3, nullptr, brushes[level]);
			i++;
		}
		i = 0;
		while (i < 16)
		{
			dimg->DelBrush(brushes[i]);
			i++;
		}
	}

public:
	ModelControl(NN<UI::GUICore> ui, NN<UI::GUIClientControl> parent, NN<Media::DrawEngine> eng, NN<Media::ColorManagerSess> colorSess, NN<Media::Engine3D> engine3d, NN<Math::Model3D> model, NN<UI::GUILabel> lblPosition) : UI::GUICustomDraw(ui, parent, eng, colorSess)
	{
		this->model = model;
		this->lblPosition = lblPosition;
		this->frameValid = false;
		this->frameHardware = false;
		this->frameSize = Math::Size2D<UIntOS>(0, 0);
		this->engine3d = engine3d;
		this->scene = this->engine3d->CreateScene(this->GetHandle());
		this->mouseDown = false;
		this->lastMouse = Math::Coord2D<IntOS>(0, 0);
		this->yaw = 0.65;
		this->pitch = 0.45;
		this->panX = 0;
		this->panY = 0;
		this->zoom = 1;
		this->frameCount = 0;
		this->viewTris = nullptr;
		this->viewTriCap = 0;
		this->textureCount = model->GetTextureCount();
		this->textures = new TextureImage[this->textureCount]();
		this->hasTextures = false;
		this->softwareTexturesReady = false;
		this->hardwareTextureFailed = false;
		for (UIntOS i = 0; i < this->textureCount; i++)
		{
			NN<Math::Model3D::Texture> texture;
			if (model->GetTexture(i).SetTo(texture) && texture->image.NotNull())
				this->hasTextures = true;
		}
	}

	UInt64 GetFrameCount() const
	{
		return this->frameCount;
	}

	void DetachPositionLabel()
	{
		this->lblPosition = nullptr;
	}

	virtual ~ModelControl()
	{
		NN<Media::Engine3DScene> scene;
		if (this->scene.SetTo(scene))
			this->engine3d->DeleteScene(scene);
		for (UIntOS i = 0; i < this->textureCount; i++)
		{
			if (this->textures[i].owned)
				this->textures[i].image.Delete();
		}
		delete [] this->textures;
		delete [] this->viewTris;
	}
};

void __stdcall SSWR::AVIRead::AVIRModel3DViewerForm::OnTimerTick(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRModel3DViewerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRModel3DViewerForm>();
	Int64 currTime = Data::DateTimeUtil::GetCurrTimeMillis();
	Int64 elapsed = currTime - me->lastFPSUpdate;
	if (elapsed <= 0)
		return;

	UInt64 frameCount = me->modelCtrl->GetFrameCount();
	Double fps = (Double)(frameCount - me->lastFPSFrameCount) * 1000.0 / (Double)elapsed;
	UTF8Char sbuff[128];
	UnsafeArray<UTF8Char> sptr = Text::StrUIntOS(sbuff, me->model->GetCount());
	sptr = Text::StrConcatC(sptr, UTF8STRC(" triangles, "));
	sptr = Text::StrDouble(sptr, fps, 3, Text::DoubleStyleC);
	sptr = Text::StrConcatC(sptr, UTF8STRC(" FPS"));
	me->lblInfo->SetText(CSTRZP(sbuff, sptr));

	me->lastFPSFrameCount = frameCount;
	me->lastFPSUpdate = currTime;
}

SSWR::AVIRead::AVIRModel3DViewerForm::AVIRModel3DViewerForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<Math::Model3D> model) : UI::GUIForm(parent, 1024, 768, ui)
{
	this->core = core;
	this->model = model;
	this->lastFPSFrameCount = 0;
	this->lastFPSUpdate = Data::DateTimeUtil::GetCurrTimeMillis();
	this->engine3d = Media::Engine3DFactory::CreateEngine3D();
	this->colorSess = this->core->GetColorManager()->CreateSess(this->GetHMonitor());
	this->SetText(model->GetSourceNameObj()->ToCString());
	this->SetFont(nullptr, 8.25, false);
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
	this->lblInfo = ui->NewLabel(*this, CSTR(""));
	this->lblInfo->SetDockType(UI::GUIControl::DockType::Top);
	this->lblInfo->SetRect(0, 0, 100, 26, false);
	UTF8Char sbuff[128];
	UnsafeArray<UTF8Char> sptr = Text::StrUIntOS(sbuff, model->GetCount());
	sptr = Text::StrConcatC(sptr, UTF8STRC(" triangles, -- FPS"));
	this->lblInfo->SetText(CSTRZP(sbuff, sptr));
	NN<UI::GUILabel> lblPosition = ui->NewLabel(*this, CSTR(""));
	lblPosition->SetDockType(UI::GUIControl::DockType::Top);
	lblPosition->SetRect(0, 0, 100, 26, false);
	NEW_CLASSNN(this->modelCtrl, ModelControl(ui, *this, this->core->GetDrawEngine(), this->colorSess, this->engine3d, model, lblPosition));
	this->modelCtrl->SetDockType(UI::GUIControl::DockType::Fill);
	this->AddTimer(1000, OnTimerTick, this);
}

SSWR::AVIRead::AVIRModel3DViewerForm::~AVIRModel3DViewerForm()
{
	this->modelCtrl->DetachPositionLabel();
	this->ClearChildren();
	this->engine3d.Delete();
	this->model.Delete();
	this->core->GetDrawEngine()->EndColorSess(this->colorSess);
	this->core->GetColorManager()->DeleteSess(this->colorSess);
}

void SSWR::AVIRead::AVIRModel3DViewerForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}