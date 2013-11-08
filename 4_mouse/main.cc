#include <GL/glew.h> // pour les extentions
#include <GL/gl.h>
#include <wx/wx.h>
#include <wx/glcanvas.h>
#include <iostream>

#include "glmatrix.hh"
#include "glshader.hh"

using namespace std;

class GLView : public wxGLCanvas
{
public:
	GLView(wxFrame* parent, int* args);
	~GLView();

	void initGL();
	void resized(wxSizeEvent& evt);
	void render(wxPaintEvent& evt);

	void keyPressed(wxKeyEvent& event);
	void mousePress(wxMouseEvent& event);
	void mouseMoved(wxMouseEvent& event);

private:

	wxGLContext *m_context;
	
	GLShader m_prog;
	GLMatrix m_viewMatrix, m_projMatrix;
	
	float mouse_x, mouse_y;
	
DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(GLView, wxGLCanvas)
	EVT_SIZE(GLView::resized)
	EVT_KEY_DOWN(GLView::keyPressed)
	EVT_MOTION(GLView::mouseMoved)
	EVT_LEFT_DOWN(GLView::mousePress)
	EVT_PAINT(GLView::render)
END_EVENT_TABLE()

GLView::GLView(wxFrame* parent, int* args)
	: wxGLCanvas(parent, wxID_ANY, args, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE)
	, m_context(nullptr)
{
}

GLView::~GLView()
{
	if (m_context)
		delete m_context;
}

// ------------------------- GLSL shaders ------------------------------
// vertex shader
static const GLchar *vsrc = GLSL(130,
in vec2 vertex;
uniform mat4 proj;
uniform mat4 view;
out vec2 p;
void main(void)
{
//	p = (gl_ModelViewMatrix * gl_Vertex).xy; // vieille méthode
	vec4 v = vec4(vertex, 0, 1);
	p = (view * v).xy; // nouvelle méthode : avec la matrice passée dans une varialbe uniform

//	gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
	gl_Position = proj * view * v;
}
);

// fragment shader
static const GLchar *fsrc = GLSL(130,
in vec2 p;
out vec4 color;
void main (void)
{
	const float d = 0.1; 
	vec2 m = mod(p, d);
	m = step(d/2, m);
	const vec4 c1 = vec4(0.5,1,0, 0); 
	const vec4 c2 = vec4(1,0.2,0.2, 0); 
	bool k = bool(m.x) ^^ bool(m.y);
	color = k ? c1 : c2;
}
); 

void GLView::initGL()
{
	cout << "OpenGL Initialisation .................." << flush;
	m_context = new wxGLContext(this);
	SetCurrent(*m_context);
	
	glewInit(); // glew charge les extensions disponibles
	
	//cout << "opengl : " << glGetString(GL_VERSION) << endl;
	//cout << "glsl : " << glGetString(GL_SHADING_LANGUAGE_VERSION) << endl;
	//cout << "exts : " << glGetString(GL_EXTENSIONS) << endl;

	m_prog.init();
	m_prog.addVertexSourceCode(vsrc);
	m_prog.addFragmentSourceCode(fsrc);
	m_prog.bindAttributeLocation("vertex", 0);
	m_prog.link();

	glClearColor(0.0, 0.0, 0.0, 1.0);
	//glHint(GL_FRAGMENT_SHADER_DERIVATIVE_HINT, GL_NICEST);

	wxSizeEvent evt;
	resized(evt);
	cout << "ok" << endl;
}
	
void GLView::resized(wxSizeEvent& event)
{
	wxGLCanvas::OnSize(event);
	if (m_context) {
		int w, h;
		GetClientSize(&w, &h);
		SetCurrent(*m_context);
		glViewport(0, 0, (GLint)w, (GLint)h);

		//glMatrixMode(GL_PROJECTION);    // OpenGL 1
		//glLoadIdentity();
		//gluPerspective(75.0, float(w) / float(h?h:1), 0.01, 1000);
		
		m_prog.bind(); // OpenGL 3
		float x = float(w) / float(h?h:1);
		m_projMatrix = GLMatrix::ortho(-x, x, -1, 1, -1, 1);
		m_prog.setUniformMatrix("proj", m_projMatrix);
		m_prog.release();
	}
	event.Skip();
}

void GLView::render(wxPaintEvent& )
{
	if (!m_context) return;
	//cout << "drawing" << endl;
	SetCurrent(*m_context);

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//glMatrixMode(GL_MODELVIEW);
	//glLoadIdentity();	
	//glLoadMatrixf(m_viewMatrix.data()); // Copie la matrice dans la matrice MODELVIEW de opengl (vieille méthode)

	m_prog.bind(); // active le GLShader
	m_prog.setUniformMatrix("view", m_viewMatrix); // Copie la matrice dans le shader (OpenGL 3!)
	
	glEnable(GL_DEPTH_TEST); // utile meme en 2d si on veut superposer des trucs


	// Il existe un tas de moyen différent pour envoyer des verticies à dessiner.
	glBegin(GL_QUADS); // dessine un rectangle
	glVertexAttrib2f(0, 0, 0);
	glVertexAttrib2f(0, 1, 0);
	glVertexAttrib2f(0, 1, 1);
	glVertexAttrib2f(0, 0, 1);
	glEnd();

	int w, h;
	GetClientSize(&w, &h);
	cout << mouse_x << " " << mouse_y << endl;
	float ax = mouse_x / float(w); ax = 2.0 * ax - 1.0;
	float ay = (h-mouse_y) / float(h); ay = 2.0 * ay - 1.0;
	GLMatrix inv = m_viewMatrix.inverted() * m_projMatrix.inverted();
	float bx = ax * inv(0,0) + ay * inv(0,1) + inv(0,3);
	float by = ax * inv(1,0) + ay * inv(1,1) + inv(1,3);
	
	// dessine un triangle
    const GLfloat quad[8] = {bx, by, 0,-1, -1,-1};
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, quad);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDisableVertexAttribArray(0);

  

	m_prog.release();

	glFlush();
	SwapBuffers();
}

// EVENTS
void GLView::keyPressed(wxKeyEvent& event)
{
	switch(event.GetKeyCode()) {
	case 'Q':
		// quit ?
		cout << "bye bye" << endl;
		break;
	case 'W':
		// Multiplie la matrice à droite
		// NEW_VIEW = OLD_VIEW . TRANSLATION
		m_viewMatrix *= GLMatrix::translate(0, -0.1, 0);
		Refresh(false);
		break;
	case 'S':
		m_viewMatrix *= GLMatrix::translate(0, 0.1, 0);
		Refresh(false);
		break;
	case 'A':
		m_viewMatrix *= GLMatrix::translate(0.1, 0, 0);
		Refresh(false);
		break;
	case 'D':
		m_viewMatrix *= GLMatrix::translate(-0.1, 0, 0);
		Refresh(false);
		break;
	}
	event.Skip();
}

void GLView::mousePress(wxMouseEvent& event)
{
	long x, y;
	event.GetPosition(&x, &y);
	mouse_x = x;
	mouse_y = y;
	Refresh(false);
	event.Skip();
}

void GLView::mouseMoved(wxMouseEvent& event)
{
	long x, y;
	event.GetPosition(&x, &y);
	mouse_x = x;
	mouse_y = y;
	
	if (event.LeftIsDown()) {
		Refresh(false);
	}
	if (event.RightIsDown()) {
		Refresh(false);
	}
	event.Skip();
}








class MyApp: public wxApp
{
private:
	bool OnInit() override;

	wxFrame *_frame;
	GLView *_glPane;
};

IMPLEMENT_APP(MyApp)

bool MyApp::OnInit()
{
	if (!wxApp::OnInit())
		return false;
	
	cout << "wxWidget Initialisation ................" << flush;

	wxBoxSizer* sizer = new wxBoxSizer(wxHORIZONTAL);
	_frame = new wxFrame((wxFrame *)NULL, -1,  wxT("main"), wxPoint(50,50), wxSize(500,500));

	int args[] = {WX_GL_RGBA, WX_GL_DOUBLEBUFFER, WX_GL_DEPTH_SIZE, 16, 0};

	_glPane = new GLView(_frame, args);
	sizer->Add(_glPane, 1, wxEXPAND);

	_frame->SetSizer(sizer);
	_frame->SetAutoLayout(true);

	_frame->Show();

	cout << "ok" << endl;

	_glPane->initGL();
	
	return true;
}
