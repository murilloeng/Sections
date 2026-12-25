//std
#include <cmath>
#include <cstdio>
#include <algorithm>

//Canvas
#include "Canvas/inc/Math/vec2.hpp"
#include "Canvas/inc/Objects/Tessellator.hpp"

//Sections
#include "Sections/inc/Mesh/Boundary.hpp"

namespace sections
{
	//static
	uint32_t Boundary::m_mesh = 8;

	//constructor
	Boundary::Boundary(void) : m_offsets{0}
	{
		return;
	}

	//destructor
	Boundary::~Boundary(void)
	{
		return;
	}

	//data
	uint32_t Boundary::mesh(void)
	{
		return m_mesh;
	}
	uint32_t Boundary::mesh(uint32_t mesh)
	{
		return m_mesh = mesh;
	}

	uint32_t Boundary::outlines(void) const
	{
		return m_offsets.size() - 1;
	}
	uint32_t Boundary::points(uint32_t index) const
	{
		return m_offsets[index + 1] - m_offsets[index];
	}
	const double* Boundary::point(uint32_t index_outline, uint32_t index_point) const
	{
		return m_points.data() + 2 * (m_offsets[index_outline] + index_point);
	}

	const std::vector<double>& Boundary::points(void) const
	{
		return m_points;
	}
	const std::vector<uint32_t>& Boundary::offsets(void) const
	{
		return m_offsets;
	}
	const std::vector<uint32_t>& Boundary::triangles(void) const
	{
		return m_triangles;
	}

	//outlines
	void Boundary::add_circle(double x, double y, double r)
	{
		const uint32_t n = 4 * m_mesh;
		for(uint32_t i = 0; i < n; i++)
		{
			add_point(x + r * cos(2 * M_PI * i / n), y + r * sin(2 * M_PI * i / n));
		}
		close();
	}
	void Boundary::add_polygon(const std::vector<double>& corners)
	{
		//data
		const uint32_t nc = corners.size() / 3;
		//points
		for(uint32_t i = 0; i < nc; i++)
		{
			const double* p1 = corners.data() + 3 * ((i + nc - 1) % nc);
			const double* p2 = corners.data() + 3 * ((i + nc + 0) % nc);
			const double* p3 = corners.data() + 3 * ((i + nc + 1) % nc);
			p2[2] == 0 ? add_point(p2[0], p2[1]) : add_fillet(p1, p2, p3);
		}
		close();
	}

	//print
	void Boundary::print(void) const
	{
		for(uint32_t i = 0; i < outlines(); i++)
		{
			printf("Outline %d: %d points\n", i, points(i));
			for(uint32_t j = 0; j < points(i); j++)
			{
				printf("%+.6e %+.6e\n", point(i, j)[0], point(i, j)[1]);
			}
		}
	}

	//outlines
	void Boundary::add_point(double x, double y)
	{
		m_points.push_back(x);
		m_points.push_back(y);
	}
	void Boundary::add_fillet(const double* p1, const double* p2, const double* p3)
	{
		//data
		const double r = p2[2];
		const double a[] = {p1[0] - p2[0], p1[1] - p2[1]};
		const double b[] = {p3[0] - p2[0], p3[1] - p2[1]};
		const double na = sqrt(a[0] * a[0] + a[1] * a[1]);
		const double nb = sqrt(b[0] * b[0] + b[1] * b[1]);
		const double ta[] = {a[0] / na, a[1] / na};
		const double tb[] = {b[0] / nb, b[1] / nb};
		const double nc = sqrt((ta[0] + tb[0]) * (ta[0] + tb[0]) + (ta[1] + tb[1]) * (ta[1] + tb[1]));
		const double tc[] = {(ta[0] + tb[0]) / nc, (ta[1] + tb[1]) / nc};
		//angles
		const double t = acos(std::clamp(ta[0] * tb[0] + ta[1] * tb[1], -1.0, 1.0)) / 2;
		const double s = ta[1] * tb[0] - ta[0] * tb[1] > 0 ? +1 : -1;
		const double q = s * (M_PI - 2 * t);
		const uint32_t n = std::max(uint32_t(ceil(m_mesh * fabs(q) / (M_PI / 2))), 1U);
		//center
		const double xc = p2[0] + r / sin(t) * tc[0];
		const double yc = p2[1] + r / sin(t) * tc[1];
		const double xt = p2[0] + r / tan(t) * ta[0];
		const double yt = p2[1] + r / tan(t) * ta[1];
		const double q0 = atan2(yt - yc, xt - xc);
		//points
		for(uint32_t i = 0; i <= n; i++)
		{
			add_point(xc + r * cos(q0 + q * i / n), yc + r * sin(q0 + q * i / n));
		}
	}
	void Boundary::close(void)
	{
		//close
		m_offsets.push_back(m_points.size() / 2);
		//orientation
		const uint32_t index = outlines() - 1;
		if((index == 0) == (area(index) < 0))
		{
			double* p = m_points.data() + 2 * m_offsets[index];
			for(uint32_t i = 0, j = points(index) - 1; i < j; i++, j--)
			{
				std::swap(p[2 * i + 0], p[2 * j + 0]);
				std::swap(p[2 * i + 1], p[2 * j + 1]);
			}
		}
	}

	//geometry
	void Boundary::tessellate(void)
	{
		//data
		const uint32_t nl = outlines();
		const uint32_t np = m_points.size() / 2;
		//vertices
		std::vector<canvas::vec2> vertices(np);
		for(uint32_t i = 0; i < np; i++)
		{
			vertices[i][0] = float(m_points[2 * i + 0]);
			vertices[i][1] = float(m_points[2 * i + 1]);
		}
		//triangles
		m_triangles.resize(3 * (np + 2 * nl - 4));
		canvas::objects::Tessellator(vertices.data(), m_offsets.data(), nl, m_triangles.data()).tessellate();
	}
	double Boundary::area(uint32_t index) const
	{
		double area = 0;
		const uint32_t np = points(index);
		for(uint32_t i = 0; i < np; i++)
		{
			const double* p1 = point(index, i);
			const double* p2 = point(index, (i + 1) % np);
			area += (p1[0] * p2[1] - p1[1] * p2[0]) / 2;
		}
		return area;
	}
}